#include "settings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSettings>

Settings::Settings(QObject *parent)
    : QObject(parent)
    , m_config(new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch")))
{
    m_patterns = {
        { QStringLiteral("theme"), QStringLiteral("dark") },
        { QStringLiteral("airplane"), false },
        { QStringLiteral("lock/onSleep"), true },
        { QStringLiteral("sleep/automatic"), 10 },
        { QStringLiteral("sleep/duringMedia"), false },
        { QStringLiteral("sleep/charger"), true },
        { QStringLiteral("brightness/software"), 100 },
        { QStringLiteral("notifications/downloads"), true },
        { QStringLiteral("notifications/friends"), true },
        { QStringLiteral("notifications/online"), true },
        { QStringLiteral("notifications/sound"), true },
        { QStringLiteral("profile/historyVisible"), QStringLiteral("Amigos") },
        { QStringLiteral("profile/onlineVisible"), QStringLiteral("Todos os amigos") },
        { QStringLiteral("profile/notifyRequests"), true },
        { QStringLiteral("profile/notifyOnline"), true },
        { QStringLiteral("profile/notifyInvites"), true },
        { QStringLiteral("profile/notifyVoice"), true },
        { QStringLiteral("profile/receiveRequests"), true },
        { QStringLiteral("controllers/vibration"), true },
        { QStringLiteral("controllers/layout"), 0 },
        { QStringLiteral("system/batteryPercent"), true },
        { QStringLiteral("capture/recordVideo"), true },
    };
}

Settings::~Settings()
{
    delete m_config;
}

Settings *Settings::instance()
{
    static Settings *single = new Settings(nullptr);
    return single;
}

Settings *Settings::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instance();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

QVariant Settings::value(const QString &key, int) const
{
    const QVariant p = m_patterns.value(key);
    QVariant v = m_config->value(QStringLiteral("preferences/") + key, p);
    if (p.isValid() && v.metaType() != p.metaType() && !v.convert(p.metaType()))
        return p;
    return v;
}

void Settings::set(const QString &key, const QVariant &newOne)
{
    if (value(key) == newOne)
        return;
    m_config->setValue(QStringLiteral("preferences/") + key, newOne);
    m_config->sync();
    ++m_revision;
    emit changed(key);
}

void Settings::restoreDefaults()
{
    m_config->remove(QStringLiteral("preferences"));
    m_config->sync();
    ++m_revision;
    emit changed(QString());
}

QString Settings::version() const
{
#ifdef LBLAUNCH_VERSION
    return QStringLiteral(LBLAUNCH_VERSION);
#else
    return QStringLiteral("desenvolvimento");
#endif
}

QStringList Settings::errorsHistory(int max) const
{
    // Registro gravado pela entrada automática (/etc/profile.d/lblaunch.sh).
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation);
    QFile f(QDir(base.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/state") : base)
                .filePath(QStringLiteral("lblaunch/session.log")));
    QStringList tableRows;
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return tableRows;
    static const QRegularExpression problem(QStringLiteral("(warning|critical|fatal|error|erro|falh)"),
                                             QRegularExpression::CaseInsensitiveOption);
    while (!f.atEnd()) {
        const QString l = QString::fromUtf8(f.readLine()).trimmed();
        if (!l.isEmpty() && problem.match(l).hasMatch())
            tableRows.prepend(l);
    }
    return tableRows.mid(0, max);
}

bool Settings::exists(const QString &path) const
{
    const QDir d(path);
    return d.exists() ? !d.isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot) : QFileInfo::exists(path);
}
