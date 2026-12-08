#include "contas.h"

#include <QJSEngine>
#include <QSocketNotifier>
#include <cerrno>
#include <csignal>
#include <pty.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {
constexpr int limiteMs = 30000;
}

Contas::Contas(QObject *parent)
    : QObject(parent)
{
    m_limite.setSingleShot(true);
    connect(&m_limite, &QTimer::timeout, this, [this] { finalizar(true); });
}

Contas::~Contas()
{
    if (m_pid > 0) {
        ::kill(m_pid, SIGKILL);
        ::waitpid(m_pid, nullptr, 0);
    }
    if (m_mestre >= 0)
        ::close(m_mestre);
}

Contas *Contas::instancia()
{
    static Contas *unica = new Contas(nullptr);
    return unica;
}

Contas *Contas::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instancia();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

void Contas::tornarAdministrador(const QString &senhaRoot)
{
    const QString login = QString::fromLocal8Bit(qgetenv("USER"));
    const QString usuario = login.isEmpty() ? QString::number(getuid()) : login;
    executar(QStringLiteral("administrador"),
             {QStringLiteral("su"), QStringLiteral("-c"),
              QStringLiteral("/usr/sbin/usermod -aG sudo -- '%1'").arg(usuario), QStringLiteral("root")},
             {senhaRoot});
}

void Contas::trocarSenha(const QString &atual, const QString &nova)
{
    executar(QStringLiteral("senha"), {QStringLiteral("passwd")}, {atual, nova, nova});
}

void Contas::executar(const QString &operacao, const QStringList &comando, const QStringList &senhas)
{
    if (m_pid > 0) {
        emit terminou(operacao, false, QStringLiteral("Aguarde a operação anterior terminar."));
        return;
    }
    m_operacao = operacao;
    m_senhas = senhas;
    m_saida.clear();
    m_semResposta = false;

    std::vector<QByteArray> args;
    for (const QString &a : comando)
        args.push_back(a.toLocal8Bit());
    std::vector<char *> argv;
    for (auto &a : args)
        argv.push_back(a.data());
    argv.push_back(nullptr);

    int mestre = -1;
    const pid_t pid = forkpty(&mestre, nullptr, nullptr, nullptr);
    if (pid < 0) {
        emit terminou(operacao, false, QStringLiteral("Não foi possível iniciar a operação."));
        return;
    }
    if (pid == 0) {
        // Mensagens em inglês: as perguntas ficam previsíveis.
        setenv("LC_ALL", "C", 1);
        setenv("LANG", "C", 1);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    m_pid = pid;
    m_mestre = mestre;
    m_notificador = new QSocketNotifier(mestre, QSocketNotifier::Read, this);
    connect(m_notificador, &QSocketNotifier::activated, this, &Contas::ler);
    m_limite.start(limiteMs);
    emit ocupadoChanged();
}

void Contas::ler()
{
    char buf[512];
    const ssize_t n = ::read(m_mestre, buf, sizeof buf);
    if (n <= 0) {
        // EIO: o programa fechou o terminal (terminou).
        finalizar(false);
        return;
    }
    m_saida.append(buf, n);
    // Pergunta de senha: a última linha termina em ':'.
    const QByteArray ultima = m_saida.mid(m_saida.lastIndexOf('\n') + 1).trimmed();
    if (ultima.endsWith(':') && ultima.toLower().contains("password")) {
        if (m_senhas.isEmpty()) {
            // Perguntou de novo (ex.: senha nova recusada): não há mais o que responder.
            m_semResposta = true;
            finalizar(true);
            return;
        }
        const QByteArray resposta = m_senhas.takeFirst().toLocal8Bit() + '\n';
        ::write(m_mestre, resposta.constData(), resposta.size());
        m_saida.append('\n');
    }
}

void Contas::finalizar(bool forcado)
{
    if (m_pid <= 0)
        return;
    m_limite.stop();
    if (m_notificador) {
        m_notificador->setEnabled(false);
        m_notificador->deleteLater();
        m_notificador = nullptr;
    }
    // Lê o que sobrou antes de fechar.
    char buf[512];
    ssize_t n;
    while (!forcado && (n = ::read(m_mestre, buf, sizeof buf)) > 0)
        m_saida.append(buf, n);
    if (forcado)
        ::kill(m_pid, SIGKILL);
    int status = 0;
    ::waitpid(m_pid, &status, 0);
    ::close(m_mestre);
    m_mestre = -1;
    m_pid = -1;
    m_senhas.clear();

    const bool ok = !forcado && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    const QString mensagem = ok ? QString() : traduzirErro();
    emit ocupadoChanged();
    emit terminou(m_operacao, ok, mensagem);
}

QString Contas::traduzirErro() const
{
    const QString s = QString::fromLocal8Bit(m_saida).toLower();
    if (m_operacao == QLatin1String("administrador")) {
        if (s.contains(QLatin1String("authentication failure")) || s.contains(QLatin1String("incorrect")))
            return QStringLiteral("Senha do root incorreta.");
        return QStringLiteral("Não foi possível tornar o usuário administrador.");
    }
    if (s.contains(QLatin1String("bad password")) || s.contains(QLatin1String("too short"))
        || s.contains(QLatin1String("too simple")) || s.contains(QLatin1String("similar"))
        || s.contains(QLatin1String("palindrome")) || s.contains(QLatin1String("same as the old")))
        return QStringLiteral("A nova senha foi recusada: muito curta, simples ou parecida com a atual.");
    if (s.contains(QLatin1String("authentication token manipulation")) || s.contains(QLatin1String("authentication failure"))
        || s.contains(QLatin1String("incorrect")))
        return QStringLiteral("Senha atual incorreta.");
    if (m_semResposta)
        return QStringLiteral("A nova senha foi recusada.");
    return QStringLiteral("Não foi possível trocar a senha.");
}
