#include "users.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QJSEngine>
#include <QRandomGenerator>
#include <QRegularExpression>

#include <crypt.h>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>
#include <vector>

namespace {
const QString service = QStringLiteral("org.freedesktop.Accounts");

QDBusMessage method(const QString &path, const QString &iface, const QString &name, const QVariantList &args)
{
    auto m = QDBusMessage::createMethodCall(service, path, iface, name);
    m.setArguments(args);
    m.setInteractiveAuthorizationAllowed(true);
    return m;
}

bool inSudoGroup(const passwd *pw)
{
    const group *sudo = getgrnam("sudo");
    if (!sudo)
        return false;
    int total = 64;
    std::vector<gid_t> groups(total);
    if (getgrouplist(pw->pw_name, pw->pw_gid, groups.data(), &total) < 0) {
        groups.resize(total);
        getgrouplist(pw->pw_name, pw->pw_gid, groups.data(), &total);
    }
    for (int i = 0; i < total; ++i)
        if (groups[i] == sudo->gr_gid)
            return true;
    return false;
}

// Senha no formato do /etc/shadow (yescrypt, o padrão do Debian).
QByteArray encrypt(const QString &password)
{
    char salt[CRYPT_GENSALT_OUTPUT_SIZE];
    if (!crypt_gensalt_rn("$y$", 0, nullptr, 0, salt, sizeof salt))
        return {};
    crypt_data savedData {};
    const char *r = crypt_r(password.toUtf8().constData(), salt, &savedData);
    return r && r[0] != '*' ? QByteArray(r) : QByteArray();
}

QString errorText(const QDBusMessage &r)
{
    const QString n = r.errorName();
    if (n.contains(QLatin1String("PermissionDenied")) || n.contains(QLatin1String("NotAuthorized")) || n.contains(QLatin1String("AccessDenied")))
        return QStringLiteral("A mudança não foi autorizada.");
    if (n.contains(QLatin1String("UserExists")))
        return QStringLiteral("Já existe um usuário com esse login.");
    return QStringLiteral("Não foi possível concluir.\n") + r.errorMessage();
}
} // namespace

Users::Users(QObject *parent)
    : QObject(parent)
{
    auto *i = QDBusConnection::systemBus().interface();
    // O AccountsService é ativado pelo D-Bus: basta estar instalado.
    m_isAvailable = i && (i->isServiceRegistered(service).value() || i->activatableServiceNames().value().contains(service));
    refresh();
}

Users *Users::instance()
{
    static Users *single = new Users(nullptr);
    return single;
}

Users *Users::create(QQmlEngine *, QJSEngine *)
{
    auto *u = instance();
    QJSEngine::setObjectOwnership(u, QJSEngine::CppOwnership);
    return u;
}

bool Users::validLogin(const QString &login)
{
    static const QRegularExpression re(QStringLiteral("^[a-z][a-z0-9_-]{0,31}$"));
    return re.match(login).hasMatch();
}

void Users::refresh()
{
    QVariantList list;
    const uid_t self = getuid();
    setpwent();
    while (const passwd *pw = getpwent()) {
        // Pessoas: UID de 1000 a 59999 e shell de login.
        const QString shell = QString::fromLocal8Bit(pw->pw_shell);
        if (pw->pw_uid < 1000 || pw->pw_uid >= 60000 || shell.endsWith(QLatin1String("nologin")) || shell.endsWith(QLatin1String("false")))
            continue;
        const QString login = QString::fromLocal8Bit(pw->pw_name);
        QString name = QString::fromLocal8Bit(pw->pw_gecos).section(QLatin1Char(','), 0, 0).trimmed();
        list.append(QVariantMap{ { QStringLiteral("login"), login },
                                  { QStringLiteral("name"), name.isEmpty() ? login : name },
                                  { QStringLiteral("uid"), static_cast<int>(pw->pw_uid) },
                                  { QStringLiteral("admin"), inSudoGroup(pw) },
                                  { QStringLiteral("self"), pw->pw_uid == self } });
    }
    endpwent();
    m_list = list;
    emit listChanged();
}

void Users::call(const QDBusMessage &msg, std::function<void(const QDBusMessage &)> success)
{
    if (!m_busy) {
        m_busy = true;
        emit busyChanged();
    }
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, 120000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, success](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() == QDBusMessage::ErrorMessage)
            finish(false, errorText(r));
        else
            success(r);
    });
}

void Users::finish(bool ok, const QString &message)
{
    m_busy = false;
    emit busyChanged();
    refresh();
    emit done(ok, message);
}

void Users::create(const QString &login, const QString &name, const QString &password, bool admin)
{
    if (!validLogin(login)) {
        emit done(false, QStringLiteral("O login deve começar com letra e ter só letras minúsculas, números, - ou _."));
        return;
    }
    if (password.length() < 4) {
        emit done(false, QStringLiteral("A senha precisa ter pelo menos 4 caracteres."));
        return;
    }
    const QByteArray encrypted = encrypt(password);
    if (encrypted.isEmpty()) {
        emit done(false, QStringLiteral("Não foi possível preparar a senha."));
        return;
    }
    // CreateUser(login, nome completo, tipo: 0 comum, 1 administrador).
    call(method(QStringLiteral("/org/freedesktop/Accounts"), service, QStringLiteral("CreateUser"),
                  { login, name.trimmed().isEmpty() ? login : name.trimmed(), admin ? 1 : 0 }),
           [this, encrypted, login](const QDBusMessage &r) {
               const QString path = r.arguments().value(0).value<QDBusObjectPath>().path();
               call(method(path, service + QStringLiteral(".User"), QStringLiteral("SetPassword"), { QString::fromLatin1(encrypted), QString() }),
                      [this, login](const QDBusMessage &) { finish(true, QStringLiteral("Usuário %1 criado.").arg(login)); });
           });
}

void Users::unregister(int uid, bool deleteFiles)
{
    if (static_cast<uid_t>(uid) == getuid()) {
        emit done(false, QStringLiteral("Não é possível remover o usuário em uso."));
        return;
    }
    call(method(QStringLiteral("/org/freedesktop/Accounts"), service, QStringLiteral("DeleteUser"), { static_cast<qint64>(uid), deleteFiles }),
           [this](const QDBusMessage &) { finish(true, QStringLiteral("Usuário removido.")); });
}
