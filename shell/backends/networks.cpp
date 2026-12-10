#include "networks.h"
#include "i18n.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDBusVariant>
#include <QJSEngine>
#include <QSet>
#include <QTimer>

#include <algorithm>

using ConfigNM = QMap<QString, QVariantMap>;
Q_DECLARE_METATYPE(ConfigNM)

namespace {
const QString service = QStringLiteral("org.freedesktop.NetworkManager");
const QString root = QStringLiteral("/org/freedesktop/NetworkManager");
const QString devIface = service + QStringLiteral(".Device");
const QString ifaceWifi = service + QStringLiteral(".Device.Wireless");
const QString ifaceAp = service + QStringLiteral(".AccessPoint");
const QString activeIface = service + QStringLiteral(".Connection.Active");
const QString configPath = root + QStringLiteral("/Settings");
const QString ifaceConfig = service + QStringLiteral(".Settings");
const QString connectionIface = service + QStringLiteral(".Settings.Connection");

QDBusConnection systemBus() { return QDBusConnection::systemBus(); }

bool nmRunning()
{
    auto *i = systemBus().interface();
    return i && i->isServiceRegistered(service).value();
}

// Calls built by hand (no QDBusInterface, which does blocking introspection)
// and with a short timeout, so the interface never freezes.
QDBusMessage message(const QString &path, const QString &iface, const QString &method, const QVariantList &args = {})
{
    auto m = QDBusMessage::createMethodCall(service, path, iface, method);
    m.setArguments(args);
    return m;
}

QDBusMessage call(const QString &path, const QString &iface, const QString &method, const QVariantList &args = {})
{
    return systemBus().call(message(path, iface, method, args), QDBus::Block, 2000);
}

QVariant prop(const QString &path, const QString &iface, const QString &name)
{
    QDBusReply<QVariant> r = call(path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"), { iface, name });
    return r.isValid() ? r.value() : QVariant();
}

void setProp(const QString &path, const QString &iface, const QString &name, const QVariant &value)
{
    call(path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Set"), { iface, name, QVariant::fromValue(QDBusVariant(value)) });
}

QList<QDBusObjectPath> paths(const QString &path, const QString &iface, const QString &method)
{
    QDBusReply<QList<QDBusObjectPath>> r = call(path, iface, method);
    return r.isValid() ? r.value() : QList<QDBusObjectPath>();
}

ConfigNM setting(const QString &connection)
{
    QDBusReply<ConfigNM> r = call(connection, connectionIface, QStringLiteral("GetSettings"));
    return r.isValid() ? r.value() : ConfigNM();
}

// Most common failure reasons (NMActiveConnectionStateReason).
QString reasonText(uint reason)
{
    switch (reason) {
    case 9: // NO_SECRETS
        return trUi("Wrong or missing password.");
    case 5: // CONNECT_TIMEOUT
    case 6: // SERVICE_START_TIMEOUT
        return trUi("The network took too long to respond.");
    case 10: // LOGIN_FAILED
        return trUi("The network refused access.");
    default:
        return trUi("Could not connect to the network.");
    }
}
} // namespace

Networks::Networks(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<ConfigNM>();
    systemBus().connect(service, root, service, QStringLiteral("StateChanged"), this, SLOT(refresh()));
    refresh();
    auto *t = new QTimer(this);
    t->setInterval(15000);
    connect(t, &QTimer::timeout, this, &Networks::refresh);
    t->start();
}

Networks *Networks::instance()
{
    static Networks *single = new Networks(nullptr);
    return single;
}

Networks *Networks::create(QQmlEngine *, QJSEngine *)
{
    auto *r = instance();
    QJSEngine::setObjectOwnership(r, QJSEngine::CppOwnership);
    return r;
}

QString Networks::describeSecurity(uint flags, uint wpa, uint rsn, bool *supported)
{
    // NM80211ApSecurityFlags: PSK 0x100, 802.1X 0x200, SAE 0x400, OWE 0x800.
    bool ok = true;
    QString caption;
    if (rsn & 0x400)
        caption = QStringLiteral("WPA3-SAE");
    else if (rsn & 0x100)
        caption = QStringLiteral("WPA2-PSK");
    else if (wpa & 0x100)
        caption = QStringLiteral("WPA-PSK");
    else if ((rsn | wpa) & 0x200) {
        caption = QStringLiteral("WPA2-Enterprise");
        ok = false; // asks for a user and a certificate: outside Lobby for now
    } else if (rsn & 0x800)
        caption = QStringLiteral("OWE");
    else if (flags & 0x1)
        caption = QStringLiteral("WEP");
    else
        caption = QStringLiteral("Open");
    if (supported)
        *supported = ok;
    return caption;
}

QString Networks::bandOf(uint mhz)
{
    if (mhz >= 5925) return QStringLiteral("6 GHz");
    if (mhz >= 4900) return QStringLiteral("5 GHz");
    if (mhz >= 2400) return uiLocale().toString(2.4, 'f', 1) + QStringLiteral(" GHz");
    return {};
}

int Networks::channel(uint mhz)
{
    if (mhz == 2484) return 14;
    if (mhz >= 2412 && mhz < 2484) return int(mhz - 2407) / 5;
    if (mhz >= 5925) return int(mhz - 5950) / 5;
    if (mhz >= 4900) return int(mhz - 5000) / 5;
    return 0;
}

QString Networks::savedPath(const QString &ssid) const
{
    for (const auto &c : paths(configPath, ifaceConfig, QStringLiteral("ListConnections"))) {
        const ConfigNM cfg = setting(c.path());
        if (cfg.value(QStringLiteral("connection")).value(QStringLiteral("type")).toString() == QLatin1String("802-11-wireless")
            && cfg.value(QStringLiteral("802-11-wireless")).value(QStringLiteral("ssid")).toByteArray() == ssid.toUtf8())
            return c.path();
    }
    return {};
}

void Networks::refresh()
{
    QString device;
    const QList<QDBusObjectPath> devices = nmRunning() ? paths(root, service, QStringLiteral("GetDevices")) : QList<QDBusObjectPath>();
    for (const auto &d : devices) {
        if (prop(d.path(), devIface, QStringLiteral("DeviceType")).toUInt() == 2) {
            device = d.path();
            break;
        }
    }
    m_device = device;
    m_wifiEnabled = device.isEmpty() ? false : prop(root, service, QStringLiteral("WirelessEnabled")).toBool();

    QVariantList list, savedNetworks;
    QVariantMap details;
    QString security;
    if (!device.isEmpty()) {
        // Saved networks, by name (and whether they have a password).
        QSet<QByteArray> saved;
        QList<QPair<QByteArray, bool>> savedInOrder;
        for (const auto &c : paths(configPath, ifaceConfig, QStringLiteral("ListConnections"))) {
            const ConfigNM cfg = setting(c.path());
            if (cfg.value(QStringLiteral("connection")).value(QStringLiteral("type")).toString() != QLatin1String("802-11-wireless"))
                continue;
            const QByteArray ssid = cfg.value(QStringLiteral("802-11-wireless")).value(QStringLiteral("ssid")).toByteArray();
            if (ssid.isEmpty() || saved.contains(ssid))
                continue;
            saved.insert(ssid);
            savedInOrder.append({ ssid, cfg.contains(QStringLiteral("802-11-wireless-security")) });
        }
        const QString isActive = prop(device, ifaceWifi, QStringLiteral("ActiveAccessPoint")).value<QDBusObjectPath>().path();
        QHash<QString, QVariantMap> byName; // one item per name, the one with the strongest signal
        for (const auto &ap : paths(device, ifaceWifi, QStringLiteral("GetAllAccessPoints"))) {
            const QByteArray rawSsid = prop(ap.path(), ifaceAp, QStringLiteral("Ssid")).toByteArray();
            const QString ssid = QString::fromUtf8(rawSsid);
            if (ssid.isEmpty())
                continue; // hidden network
            const int sig = prop(ap.path(), ifaceAp, QStringLiteral("Strength")).toInt();
            const bool connected = ap.path() == isActive;
            if (byName.contains(ssid) && !connected && byName[ssid].value(QStringLiteral("sig")).toInt() >= sig)
                continue;
            bool supported = true;
            const QString seg = describeSecurity(prop(ap.path(), ifaceAp, QStringLiteral("Flags")).toUInt(),
                                                   prop(ap.path(), ifaceAp, QStringLiteral("WpaFlags")).toUInt(),
                                                   prop(ap.path(), ifaceAp, QStringLiteral("RsnFlags")).toUInt(), &supported);
            if (connected) {
                security = seg;
                const uint mhz = prop(ap.path(), ifaceAp, QStringLiteral("Frequency")).toUInt();
                details = { { QStringLiteral("bandOf"), bandOf(mhz) }, { QStringLiteral("channel"), channel(mhz) },
                             { QStringLiteral("sig"), sig } };
            }
            byName[ssid] = { { QStringLiteral("ssid"), ssid },
                              { QStringLiteral("sig"), sig },
                              { QStringLiteral("security"), seg },
                              { QStringLiteral("secured"), seg != QLatin1String("Open") },
                              { QStringLiteral("connected"), connected || byName.value(ssid).value(QStringLiteral("connected")).toBool() },
                              { QStringLiteral("saved"), saved.contains(rawSsid) },
                              { QStringLiteral("supported"), supported } };
        }
        QList<QVariantMap> sorted = byName.values();
        // Connected first, then saved, then by signal.
        std::sort(sorted.begin(), sorted.end(), [](const QVariantMap &a, const QVariantMap &b) {
            const auto key = [](const QVariantMap &m) {
                return std::make_tuple(!m.value(QStringLiteral("connected")).toBool(), !m.value(QStringLiteral("saved")).toBool(),
                                       -m.value(QStringLiteral("sig")).toInt());
            };
            return key(a) < key(b);
        });
        for (const auto &m : sorted) {
            list.append(m);
            if (m.value(QStringLiteral("saved")).toBool()) {
                QVariantMap r = m;
                r[QStringLiteral("inRange")] = true;
                savedNetworks.append(r);
            }
        }
        // Saved ones out of range, after the ones nearby.
        for (const auto &[rawSsid, secured] : std::as_const(savedInOrder)) {
            const QString ssid = QString::fromUtf8(rawSsid);
            if (byName.contains(ssid))
                continue;
            savedNetworks.append(QVariantMap { { QStringLiteral("ssid"), ssid },
                                             { QStringLiteral("sig"), 0 },
                                             { QStringLiteral("security"), secured ? QStringLiteral("WPA2-PSK") : QStringLiteral("Open") },
                                             { QStringLiteral("secured"), secured },
                                             { QStringLiteral("connected"), false },
                                             { QStringLiteral("saved"), true },
                                             { QStringLiteral("supported"), true },
                                             { QStringLiteral("inRange"), false } });
        }
    }
    m_networks = list;
    m_saved = savedNetworks;
    m_wifiDetails = details;
    m_currentSecurity = security;
    emit changed();
}

void Networks::search()
{
    if (m_device.isEmpty())
        return;
    systemBus().asyncCall(message(m_device, ifaceWifi, QStringLiteral("RequestScan"), { QVariantMap() }));
    // The new list arrives a few seconds later.
    QTimer::singleShot(4000, this, &Networks::refresh);
}

void Networks::enableWifi(bool isOn)
{
    setProp(root, service, QStringLiteral("WirelessEnabled"), isOn);
    setProp(root, service, QStringLiteral("WwanEnabled"), isOn);
    QTimer::singleShot(500, this, &Networks::refresh);
}

void Networks::connectTo(const QString &ssid, const QString &password)
{
    if (m_device.isEmpty() || m_connecting)
        return;
    const QString saved = savedPath(ssid);
    QDBusPendingCall pendingCall = QDBusPendingCall::fromCompletedCall(QDBusMessage());
    if (!saved.isEmpty() && password.isEmpty()) {
        pendingCall = systemBus().asyncCall(message(root, service, QStringLiteral("ActivateConnection"),
                                                  { QVariant::fromValue(QDBusObjectPath(saved)), QVariant::fromValue(QDBusObjectPath(m_device)),
                                                    QVariant::fromValue(QDBusObjectPath(QStringLiteral("/"))) }), 30000);
    } else {
        if (!saved.isEmpty()) { // new password for a saved network: recreate it
            call(saved, connectionIface, QStringLiteral("Delete"));
        }
        ConfigNM cfg;
        cfg[QStringLiteral("connection")] = { { QStringLiteral("id"), ssid }, { QStringLiteral("type"), QStringLiteral("802-11-wireless") } };
        cfg[QStringLiteral("802-11-wireless")] = { { QStringLiteral("ssid"), ssid.toUtf8() }, { QStringLiteral("mode"), QStringLiteral("infrastructure") } };
        QString seg;
        for (const auto &r : std::as_const(m_networks))
            if (r.toMap().value(QStringLiteral("ssid")).toString() == ssid)
                seg = r.toMap().value(QStringLiteral("security")).toString();
        if (seg == QLatin1String("WPA3-SAE"))
            cfg[QStringLiteral("802-11-wireless-security")] = { { QStringLiteral("key-mgmt"), QStringLiteral("sae") }, { QStringLiteral("psk"), password } };
        else if (seg == QLatin1String("WEP"))
            cfg[QStringLiteral("802-11-wireless-security")] = { { QStringLiteral("key-mgmt"), QStringLiteral("none") }, { QStringLiteral("wep-key0"), password },
                                                                { QStringLiteral("wep-key-type"), 1u } };
        else if (seg != QLatin1String("Open") && seg != QLatin1String("OWE"))
            cfg[QStringLiteral("802-11-wireless-security")] = { { QStringLiteral("key-mgmt"), QStringLiteral("wpa-psk") }, { QStringLiteral("psk"), password } };
        pendingCall = systemBus().asyncCall(message(root, service, QStringLiteral("AddAndActivateConnection"),
                                                  { QVariant::fromValue(cfg), QVariant::fromValue(QDBusObjectPath(m_device)),
                                                    QVariant::fromValue(QDBusObjectPath(QStringLiteral("/"))) }), 30000);
    }
    m_connecting = true;
    m_ssidConnecting = ssid;
    emit connectingChanged();
    auto *w = new QDBusPendingCallWatcher(pendingCall, this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() == QDBusMessage::ErrorMessage) {
            finishConnection(false, trUi("Could not connect to the network.\n") + r.errorMessage());
            return;
        }
        // ActivateConnection → o; AddAndActivateConnection → (o, o).
        const auto args = r.arguments();
        m_activation = args.value(args.size() > 1 ? 1 : 0).value<QDBusObjectPath>().path();
        systemBus().connect(service, m_activation, activeIface, QStringLiteral("StateChanged"), this, SLOT(activationState(uint, uint)));
        // If it was already active or finished before the signal arrived.
        const uint currentState = prop(m_activation, activeIface, QStringLiteral("State")).toUInt();
        if (currentState == 2 || currentState >= 3)
            activationState(currentState, 0);
        QTimer::singleShot(45000, this, [this, path = m_activation]() {
            if (m_connecting && m_activation == path)
                finishConnection(false, trUi("The network took too long to respond."));
        });
    });
}

void Networks::activationState(uint currentState, uint reason)
{
    // NMActiveConnectionState: 1 ativando, 2 ativa, 3 desativando, 4 desativada.
    if (!m_connecting)
        return;
    if (currentState == 2)
        finishConnection(true, trUi("Connected to %1.").arg(m_ssidConnecting));
    else if (currentState >= 3)
        finishConnection(false, reasonText(reason));
}

void Networks::finishConnection(bool ok, const QString &message)
{
    if (!m_activation.isEmpty())
        systemBus().disconnect(service, m_activation, activeIface, QStringLiteral("StateChanged"), this, SLOT(activationState(uint, uint)));
    m_activation.clear();
    m_connecting = false;
    emit connectingChanged();
    emit connectionDone(ok, message);
    refresh();
}

void Networks::forget(const QString &ssid)
{
    const QString saved = savedPath(ssid);
    if (saved.isEmpty())
        return;
    call(saved, connectionIface, QStringLiteral("Delete"));
    refresh();
}

void Networks::disconnectFrom()
{
    if (m_device.isEmpty())
        return;
    call(m_device, devIface, QStringLiteral("Disconnect"));
    QTimer::singleShot(500, this, &Networks::refresh);
}
