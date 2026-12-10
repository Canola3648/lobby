#include "accounts.h"

#include <QJSEngine>
#include <QSocketNotifier>
#include <cerrno>
#include <csignal>
#include <pty.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace {
constexpr int limitMs = 30000;
}

Accounts::Accounts(QObject *parent)
    : QObject(parent)
{
    m_limit.setSingleShot(true);
    connect(&m_limit, &QTimer::timeout, this, [this] { finish(true); });
}

Accounts::~Accounts()
{
    if (m_pid > 0) {
        ::kill(m_pid, SIGKILL);
        ::waitpid(m_pid, nullptr, 0);
    }
    if (m_master >= 0)
        ::close(m_master);
}

Accounts *Accounts::instance()
{
    static Accounts *single = new Accounts(nullptr);
    return single;
}

Accounts *Accounts::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instance();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

void Accounts::makeAdmin(const QString &rootPassword)
{
    const QString login = QString::fromLocal8Bit(qgetenv("USER"));
    const QString user = login.isEmpty() ? QString::number(getuid()) : login;
    run(QStringLiteral("admin"),
             {QStringLiteral("su"), QStringLiteral("-c"),
              QStringLiteral("/usr/sbin/usermod -aG sudo -- '%1'").arg(user), QStringLiteral("root")},
             {rootPassword});
}

void Accounts::changePassword(const QString &current, const QString &newOne)
{
    run(QStringLiteral("password"), {QStringLiteral("passwd")}, {current, newOne, newOne});
}

void Accounts::run(const QString &operation, const QStringList &command, const QStringList &passwords)
{
    if (m_pid > 0) {
        emit ended(operation, false, QStringLiteral("Aguarde a operação anterior terminar."));
        return;
    }
    m_operation = operation;
    m_passwords = passwords;
    m_output.clear();
    m_noReply = false;

    std::vector<QByteArray> args;
    for (const QString &a : command)
        args.push_back(a.toLocal8Bit());
    std::vector<char *> argv;
    for (auto &a : args)
        argv.push_back(a.data());
    argv.push_back(nullptr);

    int master = -1;
    const pid_t pid = forkpty(&master, nullptr, nullptr, nullptr);
    if (pid < 0) {
        emit ended(operation, false, QStringLiteral("Não foi possível iniciar a operação."));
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
    m_master = master;
    m_notifier = new QSocketNotifier(master, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &Accounts::read);
    m_limit.start(limitMs);
    emit busyChanged();
}

void Accounts::read()
{
    char buf[512];
    const ssize_t n = ::read(m_master, buf, sizeof buf);
    if (n <= 0) {
        // EIO: o programa fechou o terminal (terminou).
        finish(false);
        return;
    }
    m_output.append(buf, n);
    // Pergunta de senha: a última linha termina em ':'.
    const QByteArray last = m_output.mid(m_output.lastIndexOf('\n') + 1).trimmed();
    if (last.endsWith(':') && last.toLower().contains("password")) {
        if (m_passwords.isEmpty()) {
            // Perguntou de novo (ex.: senha nova recusada): não há mais o que responder.
            m_noReply = true;
            finish(true);
            return;
        }
        const QByteArray response = m_passwords.takeFirst().toLocal8Bit() + '\n';
        ::write(m_master, response.constData(), response.size());
        m_output.append('\n');
    }
}

void Accounts::finish(bool forced)
{
    if (m_pid <= 0)
        return;
    m_limit.stop();
    if (m_notifier) {
        m_notifier->setEnabled(false);
        m_notifier->deleteLater();
        m_notifier = nullptr;
    }
    // Lê o que sobrou antes de fechar.
    char buf[512];
    ssize_t n;
    while (!forced && (n = ::read(m_master, buf, sizeof buf)) > 0)
        m_output.append(buf, n);
    if (forced)
        ::kill(m_pid, SIGKILL);
    int status = 0;
    ::waitpid(m_pid, &status, 0);
    ::close(m_master);
    m_master = -1;
    m_pid = -1;
    m_passwords.clear();

    const bool ok = !forced && WIFEXITED(status) && WEXITSTATUS(status) == 0;
    const QString message = ok ? QString() : translateError();
    emit busyChanged();
    emit ended(m_operation, ok, message);
}

QString Accounts::translateError() const
{
    const QString s = QString::fromLocal8Bit(m_output).toLower();
    if (m_operation == QLatin1String("admin")) {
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
    if (m_noReply)
        return QStringLiteral("A nova senha foi recusada.");
    return QStringLiteral("Não foi possível trocar a senha.");
}
