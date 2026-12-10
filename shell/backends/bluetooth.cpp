#include "bluetooth.h"

#include <functional>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusServiceWatcher>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusVariant>
#include <QJSEngine>
#include <QLoggingCategory>
#include <QTimer>

#include <algorithm>

Q_LOGGING_CATEGORY(logBt, "lblaunch.bluetooth")

using Interfaces = QMap<QString, QVariantMap>;
using Objects = QMap<QDBusObjectPath, Interfaces>;
Q_DECLARE_METATYPE(Interfaces)
Q_DECLARE_METATYPE(Objects)

namespace {
const QString bluez = QStringLiteral("org.bluez");
const QString adapterIface = QStringLiteral("org.bluez.Adapter1");
const QString deviceIface = QStringLiteral("org.bluez.Device1");
const QString agentPath = QStringLiteral("/lblaunch/agent");

QDBusConnection systemBus() { return QDBusConnection::systemBus(); }

// Só fala com o BlueZ se ele já estiver rodando: sem adaptador, pedir o
// serviço faria o D-Bus tentar ativá-lo e travar a interface até o timeout.
bool bluezRunning()
{
    auto *i = systemBus().interface();
    return i && i->isServiceRegistered(bluez).value();
}

QDBusMessage message(const QString &path, const QString &iface, const QString &method, const QVariantList &args = {})
{
    auto m = QDBusMessage::createMethodCall(bluez, path, iface, method);
    m.setArguments(args);
    return m;
}

void setProp(const QString &path, const QString &iface, const QString &name, const QVariant &value)
{
    systemBus().call(message(path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Set"),
                               { iface, name, QVariant::fromValue(QDBusVariant(value)) }), QDBus::Block, 2000);
}

QString errorText(const QString &name)
{
    if (name.endsWith(QLatin1String("AuthenticationFailed")) || name.endsWith(QLatin1String("AuthenticationRejected")))
        return QStringLiteral("O pareamento foi recusado pelo dispositivo.");
    if (name.endsWith(QLatin1String("AuthenticationTimeout")) || name.endsWith(QLatin1String("ConnectionAttemptFailed")))
        return QStringLiteral("O dispositivo não respondeu. Deixe-o no modo de pareamento e tente de novo.");
    if (name.endsWith(QLatin1String("NotReady")))
        return QStringLiteral("O Bluetooth está desligado.");
    if (name.endsWith(QLatin1String("AlreadyExists")))
        return QStringLiteral("O dispositivo já está pareado.");
    return QStringLiteral("Não foi possível concluir. Tente de novo.");
}

// Agente de pareamento: aceita tudo (fones e controles não têm tela nem
// teclado). Códigos fixos para os poucos aparelhos antigos que pedem PIN.
class Agent : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Agent1")
public:
    explicit Agent(QObject *parentObj) : QDBusAbstractAdaptor(parentObj) {}
public slots:
    void Release() {}
    QString RequestPinCode(const QDBusObjectPath &) { return QStringLiteral("0000"); }
    void DisplayPinCode(const QDBusObjectPath &, const QString &) {}
    uint RequestPasskey(const QDBusObjectPath &) { return 0; }
    void DisplayPasskey(const QDBusObjectPath &, uint, ushort) {}
    void RequestConfirmation(const QDBusObjectPath &, uint) {}
    void RequestAuthorization(const QDBusObjectPath &) {}
    void AuthorizeService(const QDBusObjectPath &, const QString &) {}
    void Cancel() {}
};
} // namespace

Bluetooth::Bluetooth(QObject *parent)
    : QObject(parent)
    , m_delay(new QTimer(this))
    , m_searchEnd(new QTimer(this))
{
    qDBusRegisterMetaType<Interfaces>();
    qDBusRegisterMetaType<Objects>();
    m_delay->setSingleShot(true);
    m_delay->setInterval(200);
    connect(m_delay, &QTimer::timeout, this, &Bluetooth::refresh);
    m_searchEnd->setSingleShot(true);
    m_searchEnd->setInterval(30000);
    connect(m_searchEnd, &QTimer::timeout, this, &Bluetooth::stopSearching);

    auto bus = systemBus();
    bus.connect(bluez, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("InterfacesAdded"), this, SLOT(somethingChanged()));
    bus.connect(bluez, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("InterfacesRemoved"), this, SLOT(somethingChanged()));
    // Mudanças de qualquer dispositivo ou adaptador (conectado, ligado...).
    bus.connect(bluez, QString(), QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"), this, SLOT(somethingChanged()));

    auto *agent = new QObject(this);
    new Agent(agent);
    bus.registerObject(agentPath, agent);
    // O BlueZ pode subir depois (ou reiniciar): registra o agente de novo.
    auto *watcher = new QDBusServiceWatcher(bluez, bus, QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, [this]() { registerAgent(); somethingChanged(); });
    connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this, &Bluetooth::somethingChanged);
    registerAgent();
    refresh();
}

Bluetooth *Bluetooth::instance()
{
    static Bluetooth *single = new Bluetooth(nullptr);
    return single;
}

Bluetooth *Bluetooth::create(QQmlEngine *, QJSEngine *)
{
    auto *b = instance();
    QJSEngine::setObjectOwnership(b, QJSEngine::CppOwnership);
    return b;
}

QString Bluetooth::deviceType(const QString &icon, uint kind)
{
    if (icon == QLatin1String("input-gaming"))
        return QStringLiteral("controller");
    if (icon.startsWith(QLatin1String("audio-")))
        return QStringLiteral("audio");
    // Classe do dispositivo (Bluetooth CoD): classe maior em bits 8-12.
    const uint larger = (kind >> 8) & 0x1f;
    if (larger == 0x04)
        return QStringLiteral("audio");
    if (larger == 0x05 && ((kind >> 2) & 0x0f) == 0x02)
        return QStringLiteral("controller");
    return QStringLiteral("other");
}

void Bluetooth::registerAgent()
{
    if (!bluezRunning())
        return;
    for (const char *method : { "RegisterAgent", "RequestDefaultAgent" }) {
        auto msg = QDBusMessage::createMethodCall(bluez, QStringLiteral("/org/bluez"), QStringLiteral("org.bluez.AgentManager1"),
                                                  QString::fromLatin1(method));
        msg << QVariant::fromValue(QDBusObjectPath(agentPath));
        if (qstrcmp(method, "RegisterAgent") == 0)
            msg << QStringLiteral("NoInputNoOutput");
        systemBus().call(msg, QDBus::Block, 2000);
    }
}

void Bluetooth::somethingChanged()
{
    m_delay->start();
}

void Bluetooth::refresh()
{
    QDBusReply<Objects> r;
    if (bluezRunning()) {
        const auto msg = QDBusMessage::createMethodCall(bluez, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                                                        QStringLiteral("GetManagedObjects"));
        r = systemBus().call(msg, QDBus::Block, 2000);
    }
    QString adapter;
    bool isOn = false, searching = false;
    QList<QVariantMap> list;
    if (r.isValid()) {
        const Objects objects = r.value();
        for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
            if (adapter.isEmpty() && it.value().contains(adapterIface)) {
                adapter = it.key().path();
                const QVariantMap a = it.value().value(adapterIface);
                isOn = a.value(QStringLiteral("Powered")).toBool();
                searching = a.value(QStringLiteral("Discovering")).toBool();
            }
        }
        for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
            if (!it.value().contains(deviceIface))
                continue;
            const QVariantMap d = it.value().value(deviceIface);
            if (d.value(QStringLiteral("Adapter")).value<QDBusObjectPath>().path() != adapter)
                continue;
            const QString name = d.value(QStringLiteral("Alias")).toString();
            const bool paired = d.value(QStringLiteral("Paired")).toBool();
            // Na busca, sem nome não ajuda ninguém.
            if (!paired && (name.isEmpty() || !d.contains(QStringLiteral("Name"))))
                continue;
            list.append({ { QStringLiteral("path"), it.key().path() },
                           { QStringLiteral("name"), name },
                           { QStringLiteral("type"), deviceType(d.value(QStringLiteral("Icon")).toString(), d.value(QStringLiteral("Class")).toUInt()) },
                           { QStringLiteral("paired"), paired },
                           { QStringLiteral("connected"), d.value(QStringLiteral("Connected")).toBool() },
                           { QStringLiteral("sig"), d.value(QStringLiteral("RSSI")).toInt() } });
        }
    }
    std::sort(list.begin(), list.end(), [](const QVariantMap &a, const QVariantMap &b) {
        const auto key = [](const QVariantMap &m) {
            return std::make_tuple(!m.value(QStringLiteral("connected")).toBool(), !m.value(QStringLiteral("paired")).toBool(),
                                   m.value(QStringLiteral("name")).toString().toLower());
        };
        return key(a) < key(b);
    });
    m_adapter = adapter;
    m_isOn = isOn;
    m_searching = searching;
    m_devices.clear();
    for (const auto &m : list)
        m_devices.append(m);
    emit changed();
}

void Bluetooth::setBusy(bool o)
{
    if (m_busy != o) {
        m_busy = o;
        emit busyChanged();
    }
}

void Bluetooth::turnOn(bool isOn)
{
    if (m_adapter.isEmpty())
        return;
    setProp(m_adapter, adapterIface, QStringLiteral("Powered"), isOn);
    somethingChanged();
}

void Bluetooth::search()
{
    if (m_adapter.isEmpty())
        return;
    if (!m_isOn)
        turnOn(true);
    systemBus().asyncCall(message(m_adapter, adapterIface, QStringLiteral("StartDiscovery")));
    m_searchEnd->start();
}

void Bluetooth::stopSearching()
{
    m_searchEnd->stop();
    if (m_adapter.isEmpty())
        return;
    systemBus().asyncCall(message(m_adapter, adapterIface, QStringLiteral("StopDiscovery")));
}

void Bluetooth::call(const QString &path, const QString &iface, const QString &method, const QString &success,
                       std::function<void()> after)
{
    setBusy(true);
    auto *w = new QDBusPendingCallWatcher(systemBus().asyncCall(message(path, iface, method), 60000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, success, after, method](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() == QDBusMessage::ErrorMessage) {
            qCWarning(logBt) << method << r.errorName() << r.errorMessage();
            setBusy(false);
            emit operationDone(false, errorText(r.errorName()));
        } else if (after) {
            after();
        } else {
            setBusy(false);
            emit operationDone(true, success);
        }
        somethingChanged();
    });
}

void Bluetooth::connectTo(const QString &path)
{
    stopSearching();
    bool paired = false;
    for (const auto &d : std::as_const(m_devices))
        if (d.toMap().value(QStringLiteral("path")).toString() == path)
            paired = d.toMap().value(QStringLiteral("paired")).toBool();
    auto connectLater = [this, path]() {
        setProp(path, deviceIface, QStringLiteral("Trusted"), true);
        call(path, deviceIface, QStringLiteral("Connect"), QStringLiteral("Dispositivo conectado."));
    };
    if (paired)
        connectLater();
    else
        call(path, deviceIface, QStringLiteral("Pair"), QString(), connectLater);
}

void Bluetooth::disconnectFrom(const QString &path)
{
    call(path, deviceIface, QStringLiteral("Disconnect"), QStringLiteral("Dispositivo desconectado."));
}

void Bluetooth::forget(const QString &path)
{
    if (m_adapter.isEmpty())
        return;
    systemBus().call(message(m_adapter, adapterIface, QStringLiteral("RemoveDevice"), { QVariant::fromValue(QDBusObjectPath(path)) }),
                      QDBus::Block, 2000);
    somethingChanged();
}

int Bluetooth::forgetControllers()
{
    int total = 0;
    for (const auto &d : std::as_const(m_devices)) {
        const QVariantMap m = d.toMap();
        if (m.value(QStringLiteral("paired")).toBool() && m.value(QStringLiteral("type")).toString() == QLatin1String("controller")) {
            forget(m.value(QStringLiteral("path")).toString());
            ++total;
        }
    }
    return total;
}

#include "bluetooth.moc"
