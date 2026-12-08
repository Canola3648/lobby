#include "execucao.h"
#include "biblioteca.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QJSEngine>
#include <QLoggingCategory>
#include <QSocketNotifier>
#include <QStandardPaths>
#include <QTimer>

#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(logExec, "aspis.execucao")

Execucao::Execucao(QObject *parent)
    : QObject(parent)
{
}

Execucao::~Execucao()
{
    fechar();
}

Execucao *Execucao::instancia()
{
    static Execucao *unica = new Execucao(nullptr);
    return unica;
}

Execucao *Execucao::create(QQmlEngine *, QJSEngine *)
{
    auto *e = instancia();
    QJSEngine::setObjectOwnership(e, QJSEngine::CppOwnership);
    return e;
}

void Execucao::setSocketWayland(const QString &s)
{
    if (s != m_socket) {
        m_socket = s;
        emit socketWaylandChanged();
    }
}

bool Execucao::compositorDisponivel() const
{
    if (qEnvironmentVariableIsSet("ASPIS_SEM_COMPOSITOR"))
        return false;
    const QString p = QGuiApplication::platformName();
    return p != QLatin1String("offscreen") && p != QLatin1String("minimal");
}

QProcessEnvironment Execucao::ambiente(const QProcessEnvironment &base, const QString &socket, const QString &display)
{
    QProcessEnvironment env = base;
    env.insert(QStringLiteral("WAYLAND_DISPLAY"), socket);
    env.insert(QStringLiteral("XDG_SESSION_TYPE"), QStringLiteral("wayland"));
    if (display.isEmpty())
        env.remove(QStringLiteral("DISPLAY"));
    else
        env.insert(QStringLiteral("DISPLAY"), display);
    // Bibliotecas que escolhem sozinhas: Wayland primeiro, X11 de reserva.
    env.insert(QStringLiteral("SDL_VIDEODRIVER"), QStringLiteral("wayland,x11"));
    env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland;xcb"));
    env.insert(QStringLiteral("GDK_BACKEND"), QStringLiteral("wayland,x11"));
    env.insert(QStringLiteral("MOZ_ENABLE_WAYLAND"), QStringLiteral("1"));
    env.insert(QStringLiteral("ELECTRON_OZONE_PLATFORM_HINT"), QStringLiteral("auto"));
    // Variáveis do próprio shell que não valem para o jogo.
    for (const QString &k : env.keys())
        if (k.startsWith(QLatin1String("ASPIS_")))
            env.remove(k);
    env.remove(QStringLiteral("QT_QUICK_BACKEND"));
    env.remove(QStringLiteral("QT_WAYLAND_DISABLE_WINDOWDECORATION"));
    return env;
}

bool Execucao::iniciarXwayland()
{
    const QString xwayland = QStandardPaths::findExecutable(QStringLiteral("Xwayland"));
    if (xwayland.isEmpty() || m_socket.isEmpty())
        return false;
    // -displayfd: o Xwayland escreve o número do display quando está pronto.
    int fds[2];
    if (pipe2(fds, O_CLOEXEC | O_NONBLOCK) != 0)
        return false;
    m_xwayland = new QProcess(this);
    m_xwayland->setProcessEnvironment(ambiente(QProcessEnvironment::systemEnvironment(), m_socket, QString()));
    const int escrita = fds[1];
    m_xwayland->setChildProcessModifier([escrita]() {
        fcntl(escrita, F_SETFD, 0); // o filho herda a ponta de escrita
    });
    // Rootful em tela cheia: o jogo X11 fica dentro de uma janela Wayland só.
    m_xwayland->start(xwayland, { QStringLiteral("-displayfd"), QString::number(escrita), QStringLiteral("-fullscreen"),
                                  QStringLiteral("-noreset"), QStringLiteral("-nolisten"), QStringLiteral("tcp") });
    ::close(escrita);
    m_fdDisplay = fds[0];
    m_numeroDisplay.clear();
    m_avisoDisplay = new QSocketNotifier(m_fdDisplay, QSocketNotifier::Read, this);
    connect(m_avisoDisplay, &QSocketNotifier::activated, this, [this]() {
        char buf[16];
        const ssize_t n = ::read(m_fdDisplay, buf, sizeof buf);
        if (n > 0)
            m_numeroDisplay.append(buf, n);
        if (n == 0 || m_numeroDisplay.contains('\n')) {
            bool ok = false;
            const int display = m_numeroDisplay.trimmed().toInt(&ok);
            xwaylandPronto(ok ? display : -1);
        }
    });
    m_limiteXwayland = new QTimer(this);
    m_limiteXwayland->setSingleShot(true);
    connect(m_limiteXwayland, &QTimer::timeout, this, [this]() { xwaylandPronto(-1); });
    m_limiteXwayland->start(5000);
    return true;
}

void Execucao::xwaylandPronto(int display)
{
    if (m_fdDisplay < 0)
        return; // já tratado
    delete m_avisoDisplay;
    m_avisoDisplay = nullptr;
    delete m_limiteXwayland;
    m_limiteXwayland = nullptr;
    ::close(m_fdDisplay);
    m_fdDisplay = -1;
    if (display < 0) {
        qCWarning(logExec) << "Xwayland não respondeu; o jogo abre só com Wayland";
        encerrarXwayland();
    }
    if (rodando()) // pode ter sido fechado enquanto esperava
        abrirProcesso(display);
}

void Execucao::encerrarXwayland()
{
    if (m_fdDisplay >= 0) {
        delete m_avisoDisplay;
        m_avisoDisplay = nullptr;
        delete m_limiteXwayland;
        m_limiteXwayland = nullptr;
        ::close(m_fdDisplay);
        m_fdDisplay = -1;
    }
    if (m_xwayland) {
        // Sem esperar: o Xwayland é cliente deste compositor e precisa dele
        // rodando para sair. O kill fica para depois, se não sair.
        QProcess *x = m_xwayland;
        m_xwayland = nullptr;
        x->terminate();
        QTimer::singleShot(3000, x, [x]() { x->kill(); });
        connect(x, &QProcess::finished, x, &QObject::deleteLater);
    }
}

bool Execucao::iniciar(const QString &id)
{
    auto *b = Biblioteca::instancia();
    const QStringList cmd = b->comando(id);
    if (cmd.isEmpty())
        return false;
    if (!iniciarComando(id, b->nome(id), cmd))
        return false;
    b->marcarUso(id);
    return true;
}

bool Execucao::iniciarComando(const QString &id, const QString &nome, const QStringList &comando)
{
    if (rodando() || comando.isEmpty())
        return false;
    m_id = id;
    m_nome = nome;
    m_comando = comando;
    emit estadoChanged();
    // Com o Xwayland, o jogo só abre quando o display estiver pronto.
    if (!iniciarXwayland())
        abrirProcesso(-1);
    return true;
}

void Execucao::abrirProcesso(int display)
{
    m_processo = new QProcess(this);
    m_processo->setProcessEnvironment(ambiente(QProcessEnvironment::systemEnvironment(), m_socket,
                                               display >= 0 ? QStringLiteral(":%1").arg(display) : QString()));
    m_processo->setWorkingDirectory(QDir::homePath());
    // Saída do jogo num arquivo, para depurar.
    const QString pasta = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + QStringLiteral("/aspis");
    QDir().mkpath(pasta);
    m_processo->setStandardOutputFile(pasta + QStringLiteral("/jogo.log"));
    m_processo->setProcessChannelMode(QProcess::MergedChannels);
    // Grupo de processos próprio: fechar pega também os filhos (scripts, launchers).
    m_processo->setChildProcessModifier([]() { setsid(); });
    connect(m_processo, &QProcess::finished, this, [this](int codigo) { processoTerminou(codigo); });
    const QString nome = m_nome;
    connect(m_processo, &QProcess::errorOccurred, this, [this, nome](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            emit falhou(QStringLiteral("Não foi possível abrir %1.").arg(nome));
            limpar();
        }
    });
    m_processo->start(m_comando.first(), m_comando.mid(1));
    m_pgid = m_processo->processId();
    qCInfo(logExec) << "abrindo" << m_id << m_comando << "Xwayland" << display;
}

bool Execucao::pidDoJogo(qint64 pid) const
{
    if (pid <= 0)
        return false;
    if (m_xwayland && m_xwayland->processId() == pid)
        return true;
    // Sobe pela árvore de processos até achar o grupo do jogo.
    for (int i = 0; i < 32 && pid > 1; ++i) {
        if (pid == m_pgid)
            return true;
        QFile st(QStringLiteral("/proc/%1/stat").arg(pid));
        if (!st.open(QIODevice::ReadOnly))
            return false;
        const QByteArray linha = st.readAll();
        // pid (comm) state ppid pgrp ...
        const QList<QByteArray> c = linha.mid(linha.lastIndexOf(')') + 2).split(' ');
        if (c.size() < 3)
            return false;
        if (c[2].toLongLong() == m_pgid)
            return true;
        pid = c[1].toLongLong();
    }
    return false;
}

void Execucao::fechar()
{
    if (!rodando())
        return;
    if (!m_processo) { // ainda esperando o Xwayland
        limpar();
        return;
    }
    if (m_pgid > 0) {
        ::kill(-static_cast<pid_t>(m_pgid), SIGTERM);
        const qint64 grupo = m_pgid;
        // Quem não sair em 5 s é encerrado à força.
        QTimer::singleShot(5000, QCoreApplication::instance(), [grupo]() { ::kill(-static_cast<pid_t>(grupo), SIGKILL); });
    }
    encerrarXwayland();
}

void Execucao::processoTerminou(int codigo)
{
    const QString id = m_id;
    qCInfo(logExec) << "terminou" << id << codigo;
    limpar();
    emit terminou(id, codigo);
}

void Execucao::limpar()
{
    encerrarXwayland();
    if (m_processo)
        m_processo->deleteLater();
    m_processo = nullptr;
    m_pgid = 0;
    if (!m_id.isEmpty()) {
        m_id.clear();
        m_nome.clear();
        emit estadoChanged();
    }
}
