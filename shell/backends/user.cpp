#include "user.h"
#include "i18n.h"

#include <QJSEngine>
#include <QRandomGenerator>
#include <QSettings>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>
#include <vector>

namespace {
const QColor defaultColor(0xE0, 0x68, 0x3A);
}

User::User(QObject *parent)
    : QObject(parent)
    , m_config(new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch")))
{
    if (const passwd *pw = getpwuid(getuid())) {
        m_login = QString::fromLocal8Bit(pw->pw_name);
        // Nome = primeiro campo do GECOS (nome completo); sem ele, o login.
        const QString gecos = QString::fromLocal8Bit(pw->pw_gecos).section(QLatin1Char(','), 0, 0).trimmed();
        m_systemName = gecos.isEmpty() ? m_login : gecos;
    }
    if (m_systemName.isEmpty())
        m_systemName = trUi("Player");
    updateAdmin();
}

User::~User()
{
    delete m_config;
}

User *User::instance()
{
    static User *single = new User(nullptr);
    return single;
}

User *User::create(QQmlEngine *, QJSEngine *)
{
    auto *u = instance();
    QJSEngine::setObjectOwnership(u, QJSEngine::CppOwnership);
    return u;
}

void User::updateAdmin()
{
    bool admin = false;
    if (const passwd *pw = getpwuid(getuid())) {
        int total = 64;
        std::vector<gid_t> groups(total);
        if (getgrouplist(pw->pw_name, pw->pw_gid, groups.data(), &total) < 0) {
            groups.resize(total);
            getgrouplist(pw->pw_name, pw->pw_gid, groups.data(), &total);
        }
        // Administrador = membro do grupo sudo.
        if (const group *sudo = getgrnam("sudo")) {
            for (int i = 0; i < total; ++i)
                if (groups[i] == sudo->gr_gid)
                    admin = true;
        }
    }
    if (admin != m_admin) {
        m_admin = admin;
        emit adminChanged();
    }
}

QString User::nickname() const
{
    return m_config->value(QStringLiteral("profile/nickname"), m_systemName).toString();
}

void User::setNickname(const QString &nickname)
{
    const QString clean = nickname.trimmed();
    if (clean.isEmpty() || clean == this->nickname())
        return;
    m_config->setValue(QStringLiteral("profile/nickname"), clean);
    emit profileChanged();
}

QString User::generateId()
{
    auto *r = QRandomGenerator::system();
    return QStringLiteral("LB-%1-%2-%3")
        .arg(r->bounded(10000), 4, 10, QLatin1Char('0'))
        .arg(r->bounded(10000), 4, 10, QLatin1Char('0'))
        .arg(r->bounded(10000), 4, 10, QLatin1Char('0'));
}

QString User::userId() const
{
    QString id = m_config->value(QStringLiteral("profile/userId")).toString();
    // Configuração vinda do nome antigo do projeto: o ID continua o mesmo.
    if (id.isEmpty())
        id = m_config->value(QStringLiteral("profile/aspisId")).toString();
    if (id.isEmpty() || !m_config->contains(QStringLiteral("profile/userId"))) {
        if (id.isEmpty())
            id = generateId();
        m_config->setValue(QStringLiteral("profile/userId"), id);
    }
    return id;
}

void User::issueNewId()
{
    m_config->setValue(QStringLiteral("profile/userId"), generateId());
    emit profileChanged();
}

void User::setKeyId(const QString &id)
{
    if (id.isEmpty() || m_config->value(QStringLiteral("profile/userId")).toString() == id)
        return;
    m_config->setValue(QStringLiteral("profile/userId"), id);
    m_config->setValue(QStringLiteral("profile/keyId"), true);
    emit profileChanged();
}

QColor User::iconColor() const
{
    return m_config->value(QStringLiteral("profile/color"), defaultColor).value<QColor>();
}

void User::setIconColor(const QColor &colorValue)
{
    if (colorValue == iconColor())
        return;
    m_config->setValue(QStringLiteral("profile/color"), colorValue.name());
    emit profileChanged();
}

QString User::iconDrawing() const
{
    return m_config->value(QStringLiteral("profile/drawing"), QStringLiteral("letter")).toString();
}

void User::setIconDrawing(const QString &drawing)
{
    if (drawing == iconDrawing())
        return;
    m_config->setValue(QStringLiteral("profile/drawing"), drawing);
    emit profileChanged();
}

bool User::firstBootDone() const
{
    return m_config->value(QStringLiteral("firstBoot/done"), false).toBool();
}

void User::setFirstBootDone(bool done)
{
    if (done == firstBootDone())
        return;
    m_config->setValue(QStringLiteral("firstBoot/done"), done);
    m_config->sync();
    emit firstBootDoneChanged();
}
