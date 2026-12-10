#include "performance.h"
#include "i18n.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QJSEngine>

namespace {
const QString path = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
const QString newService = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
const QString oldService = QStringLiteral("net.hadess.PowerProfiles");
const QString propertiesIface = QStringLiteral("org.freedesktop.DBus.Properties");
constexpr int deadlineMs = 3000;

// Display order, from the most economical to the fastest.
int order(const QString &p)
{
    if (p == QLatin1String("power-saver"))
        return 0;
    if (p == QLatin1String("balanced"))
        return 1;
    if (p == QLatin1String("performance"))
        return 2;
    return 3;
}
} // namespace

Performance::Performance(const QDBusConnection &bus, QObject *parent)
    : QObject(parent)
    , m_bus(bus)
{
    if (!m_bus.isConnected())
        return;
    for (const QString &s : { newService, oldService })
        m_bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                             QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"), QStringList { s },
                             QString(), this, SLOT(ownerChanged(QString, QString, QString)));
    search();
}

Performance *Performance::instance()
{
    static Performance *single = new Performance(QDBusConnection::systemBus(), nullptr);
    return single;
}

Performance *Performance::create(QQmlEngine *, QJSEngine *)
{
    auto *d = instance();
    QJSEngine::setObjectOwnership(d, QJSEngine::CppOwnership);
    return d;
}

QString Performance::name(const QString &profile)
{
    if (profile == QLatin1String("power-saver"))
        return trUi("Power saver");
    if (profile == QLatin1String("balanced"))
        return trUi("Balanced");
    if (profile == QLatin1String("performance"))
        return trUi("Performance");
    return profile;
}

void Performance::search()
{
    const QString before = m_service;
    m_service.clear();
    if (auto *iface = m_bus.interface()) {
        for (const QString &s : { newService, oldService })
            if (iface->isServiceRegistered(s)) {
                m_service = s;
                break;
            }
    }
    if (m_service.isEmpty()) {
        m_profiles.clear();
        m_profile.clear();
        emit changed();
        return;
    }
    if (m_service != before) {
        if (!before.isEmpty())
            m_bus.disconnect(before, path, propertiesIface, QStringLiteral("PropertiesChanged"), this,
                                    SLOT(dbusPropertiesChanged(QString, QVariantMap, QStringList)));
        m_bus.connect(m_service, path, propertiesIface, QStringLiteral("PropertiesChanged"), this,
                             SLOT(dbusPropertiesChanged(QString, QVariantMap, QStringList)));
    }
    readAll();
}

void Performance::readAll()
{
    auto m = QDBusMessage::createMethodCall(m_service, path, propertiesIface, QStringLiteral("GetAll"));
    m << m_service; // the interface has the same name as the service
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(m, deadlineMs), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *v) {
        v->deleteLater();
        QDBusPendingReply<QVariantMap> r = *v;
        if (r.isValid())
            apply(r.value());
    });
}

void Performance::apply(const QVariantMap &props)
{
    if (props.contains(QStringLiteral("ActiveProfile")))
        m_profile = props.value(QStringLiteral("ActiveProfile")).toString();
    if (props.contains(QStringLiteral("Profiles"))) {
        // aa{sv}: each profile is a dictionary with the key "Profile".
        QStringList list;
        const auto arg = props.value(QStringLiteral("Profiles")).value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            QVariantMap item;
            arg >> item;
            const QString p = item.value(QStringLiteral("Profile")).toString();
            if (!p.isEmpty() && !list.contains(p))
                list << p;
        }
        arg.endArray();
        std::sort(list.begin(), list.end(), [](const QString &a, const QString &b) { return order(a) < order(b); });
        m_profiles = list;
    }
    emit changed();
}

void Performance::dbusPropertiesChanged(const QString &, const QVariantMap &changedProps, const QStringList &invalidated)
{
    if (!invalidated.isEmpty())
        readAll();
    else
        apply(changedProps);
}

void Performance::ownerChanged(const QString &, const QString &, const QString &)
{
    search();
}

void Performance::set(const QString &profile)
{
    if (!isAvailable() || !m_profiles.contains(profile) || profile == m_profile)
        return;
    auto m = QDBusMessage::createMethodCall(m_service, path, propertiesIface, QStringLiteral("Set"));
    m << m_service << QStringLiteral("ActiveProfile") << QVariant::fromValue(QDBusVariant(profile));
    m.setInteractiveAuthorizationAllowed(true);
    // Shows it right away; if it fails, goes back to what the service says.
    const QString before = m_profile;
    m_profile = profile;
    emit changed();
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(m, 60000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, before](QDBusPendingCallWatcher *v) {
        v->deleteLater();
        if (v->isError()) {
            m_profile = before;
            emit changed();
            emit failed(trUi("Could not change the performance profile."));
            readAll();
        }
    });
}

void Performance::next()
{
    if (!isAvailable())
        return;
    const qsizetype i = m_profiles.indexOf(m_profile);
    set(m_profiles.at((i + 1) % m_profiles.size()));
}
