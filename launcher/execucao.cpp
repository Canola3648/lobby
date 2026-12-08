#include "execucao.h"
#include "biblioteca.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QLoggingCategory>
#include <QSocketNotifier>

#include <cerrno>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <QStandardPaths>
#include <QTimer>

#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(logExec, "lblaunch.execucao")

Execucao::Execucao(QObject *parent)
    : QObject(parent)
{
    // Saindo do shell: o jogo e o Xwayland dele não ficam órfãos.
    if (auto *app = QCoreApplication::instance())
        connect(app, &QCoreApplication::aboutToQuit, this, [this]() {
            if (m_pgid > 0) {
                ::kill(-static_cast<pid_t>(m_pgid), SIGTERM);
                ::kill(-static_cast<pid_t>(m_pgid), SIGCONT);
            }
            encerrarXwayland();
        });
}

void Execucao::sinalGrupo(int sinal) const
{
    if (m_pgid > 0)
        ::kill(-static_cast<pid_t>(m_pgid), sinal);
}

void Execucao::setSuspenso(bool s)
{
    if (s && !rodando())
        s = false;
    if (s == m_suspenso)
        return;
    m_suspenso = s;
    const qint64 agora = QDateTime::currentMSecsSinceEpoch();
    if (s) {
        m_suspensoDesde = agora;
        sinalGrupo(SIGSTOP);
    } else {
        if (m_suspensoDesde > 0)
            m_tempoSuspenso += agora - m_suspensoDesde;
        m_suspensoDesde = 0;
        sinalGrupo(SIGCONT);
    }
    qCInfo(logExec) << (s ? "suspenso" : "retomado") << m_id;
    emit suspensoChanged();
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
    if (qEnvironmentVariableIsSet("LBLAUNCH_SEM_COMPOSITOR"))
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
    // Variáveis do próprio shell que não valem para o jogo (as LBLAUNCH_NAV_
    // são do navegador, para os testes).
    for (const QString &k : env.keys())
        if (k.startsWith(QLatin1String("LBLAUNCH_")) && !k.startsWith(QLatin1String("LBLAUNCH_NAV_")))
            env.remove(k);
    env.remove(QStringLiteral("QT_QUICK_BACKEND"));
    env.remove(QStringLiteral("QT_WAYLAND_DISABLE_WINDOWDECORATION"));
    return env;
}

int Execucao::prepararDisplayX()
{
    if (QStandardPaths::findExecutable(QStringLiteral("Xwayland")).isEmpty() || m_socket.isEmpty())
        return -1;
    QDir().mkpath(QStringLiteral("/tmp/.X11-unix"));
    for (int n = 2; n < 64; ++n) {
        // Trava no padrão do X: /tmp/.X<n>-lock com o pid em 10 colunas.
        const QByteArray trava = QStringLiteral("/tmp/.X%1-lock").arg(n).toLocal8Bit();
        int fdTrava = ::open(trava.constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0444);
        if (fdTrava < 0) {
            // Trava velha (o dono morreu sem limpar): pode reaproveitar.
            QFile f(QString::fromLocal8Bit(trava));
            const qint64 dono = f.open(QIODevice::ReadOnly) ? f.readAll().trimmed().toLongLong() : 0;
            if (dono <= 0 || ::kill(pid_t(dono), 0) == 0 || errno != ESRCH)
                continue;
            ::unlink(trava.constData());
            fdTrava = ::open(trava.constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0444);
            if (fdTrava < 0)
                continue;
        }
        const QByteArray pid = QByteArray::number(qint64(getpid())).rightJustified(10, ' ') + '\n';
        if (::write(fdTrava, pid.constData(), pid.size()) < 0) { /* sem pid: só não serve de diagnóstico */ }
        ::close(fdTrava);

        const QByteArray caminho = QStringLiteral("/tmp/.X11-unix/X%1").arg(n).toLocal8Bit();
        ::unlink(caminho.constData());
        QList<int> fds;
        for (const bool abstrato : { true, false }) {
            const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
            sockaddr_un end {};
            end.sun_family = AF_UNIX;
            socklen_t tam;
            if (abstrato) {
                // "@/tmp/.X11-unix/X<n>": o primeiro byte zero marca o abstrato.
                std::memcpy(end.sun_path + 1, caminho.constData(), caminho.size());
                tam = offsetof(sockaddr_un, sun_path) + 1 + caminho.size();
            } else {
                std::memcpy(end.sun_path, caminho.constData(), caminho.size() + 1);
                tam = sizeof end;
            }
            if (fd < 0 || ::bind(fd, reinterpret_cast<sockaddr *>(&end), tam) != 0 || ::listen(fd, 16) != 0) {
                if (fd >= 0)
                    ::close(fd);
                continue;
            }
            fds << fd;
        }
        if (fds.isEmpty()) {
            ::unlink(trava.constData());
            continue;
        }
        m_fdsX = fds;
        m_displayX = n;
        for (int fd : std::as_const(m_fdsX)) {
            auto *aviso = new QSocketNotifier(fd, QSocketNotifier::Read, this);
            connect(aviso, &QSocketNotifier::activated, this, &Execucao::iniciarXwayland);
            m_avisosX << aviso;
        }
        return n;
    }
    return -1;
}

void Execucao::iniciarXwayland()
{
    // Primeiro cliente X11: agora sim sobe o Xwayland, que pega os sockets
    // já abertos (a conexão espera na fila até ele aceitar).
    qDeleteAll(m_avisosX);
    m_avisosX.clear();
    if (m_xwayland || m_displayX < 0)
        return;
    m_xwayland = new QProcess(this);
    m_xwayland->setProcessEnvironment(ambiente(QProcessEnvironment::systemEnvironment(), m_socket, QString()));
    const QList<int> fds = m_fdsX;
    m_xwayland->setChildProcessModifier([fds]() {
        for (int fd : fds)
            fcntl(fd, F_SETFD, 0); // o filho herda os sockets de escuta
    });
    QStringList args { QStringLiteral(":%1").arg(m_displayX) };
    for (int fd : fds)
        args << QStringLiteral("-listenfd") << QString::number(fd);
    // Rootful em tela cheia: o jogo X11 fica dentro de uma janela Wayland só.
    args << QStringLiteral("-fullscreen") << QStringLiteral("-noreset") << QStringLiteral("-nolock");
    m_xwayland->start(QStandardPaths::findExecutable(QStringLiteral("Xwayland")), args);
    qCInfo(logExec) << "cliente X11 conectou: Xwayland em" << args.first();
}

void Execucao::encerrarXwayland()
{
    qDeleteAll(m_avisosX);
    m_avisosX.clear();
    for (int fd : std::as_const(m_fdsX))
        ::close(fd);
    m_fdsX.clear();
    if (m_displayX >= 0) {
        ::unlink(QStringLiteral("/tmp/.X11-unix/X%1").arg(m_displayX).toLocal8Bit().constData());
        ::unlink(QStringLiteral("/tmp/.X%1-lock").arg(m_displayX).toLocal8Bit().constData());
        m_displayX = -1;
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
    QStringList cmd = b->comando(id);
    // Gamescope por jogo (opção do software): ele vira o cliente e abre o jogo.
    if (!cmd.isEmpty() && b->usaGamescope(id))
        cmd = QStringList { QStringLiteral("gamescope"), QStringLiteral("-f"), QStringLiteral("--") } + cmd;
    if (cmd.isEmpty())
        return false;
    if (!iniciarComando(id, b->nome(id), cmd))
        return false;
    b->marcarUso(id);
    return true;
}

QString Execucao::programaNavegador() const
{
    const QString aqui = QCoreApplication::applicationDirPath();
    for (const QString &c : { aqui + QStringLiteral("/lblaunch-browser"), aqui + QStringLiteral("/../browser/lblaunch-browser") })
        if (QFileInfo(c).isExecutable())
            return QFileInfo(c).canonicalFilePath();
    return QStandardPaths::findExecutable(QStringLiteral("lblaunch-browser"));
}

bool Execucao::iniciarNavegador(const QString &endereco)
{
    const QString programa = programaNavegador();
    if (programa.isEmpty()) {
        emit falhou(QStringLiteral("O navegador não está instalado (pacote lblaunch-browser)."));
        return false;
    }
    QStringList cmd{ programa };
    if (!endereco.isEmpty())
        cmd << endereco;
    return iniciarComando(QString::fromLatin1(idNavegador), QStringLiteral("Navegador"), cmd);
}

bool Execucao::iniciarComando(const QString &id, const QString &nome, const QStringList &comando)
{
    if (rodando() || comando.isEmpty())
        return false;
    m_id = id;
    m_nome = nome;
    m_comando = comando;
    emit estadoChanged();
    // O navegador é Wayland puro: sem DISPLAY, o Chromium não sobe o Xwayland à toa.
    abrirProcesso(id == QLatin1String(idNavegador) ? -1 : prepararDisplayX());
    return true;
}

void Execucao::abrirProcesso(int display)
{
    m_processo = new QProcess(this);
    m_processo->setProcessEnvironment(ambiente(QProcessEnvironment::systemEnvironment(), m_socket,
                                               display >= 0 ? QStringLiteral(":%1").arg(display) : QString()));
    m_processo->setWorkingDirectory(QDir::homePath());
    // Saída do jogo num arquivo, para depurar.
    const QString pasta = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + QStringLiteral("/lblaunch");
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
    m_inicio = QDateTime::currentMSecsSinceEpoch();
    m_tempoSuspenso = 0;
    m_suspensoDesde = 0;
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
    if (m_pgid > 0) {
        ::kill(-static_cast<pid_t>(m_pgid), SIGTERM);
        // Suspenso, o jogo só trata o SIGTERM depois de acordar.
        ::kill(-static_cast<pid_t>(m_pgid), SIGCONT);
        const qint64 grupo = m_pgid;
        // Quem não sair em 5 s é encerrado à força.
        QTimer::singleShot(5000, QCoreApplication::instance(), [grupo]() { ::kill(-static_cast<pid_t>(grupo), SIGKILL); });
    }
    encerrarXwayland();
}

void Execucao::processoTerminou(int codigo)
{
    const QString id = m_id;
    const qint64 agora = QDateTime::currentMSecsSinceEpoch();
    if (m_suspensoDesde > 0)
        m_tempoSuspenso += agora - m_suspensoDesde;
    if (m_inicio > 0)
        Biblioteca::instancia()->registrarTempo(id, qMax<qint64>(0, agora - m_inicio - m_tempoSuspenso) / 1000);
    m_inicio = 0;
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
    m_suspensoDesde = 0;
    if (m_suspenso) {
        m_suspenso = false;
        emit suspensoChanged();
    }
    if (!m_id.isEmpty()) {
        m_id.clear();
        m_nome.clear();
        emit estadoChanged();
    }
}
