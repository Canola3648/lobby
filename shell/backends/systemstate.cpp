#include "systemstate.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDebug>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJSEngine>
#include <QLocale>
#include <QTimeZone>

namespace {
constexpr int readIntervalMs = 10000;

QString readFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readAll()).trimmed();
}

QVariant dbusProperty(const QString &service, const QString &path, const QString &interface, const QString &name)
{
    QDBusInterface props(service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QDBusConnection::systemBus());
    if (!props.isValid())
        return {};
    QDBusReply<QVariant> r = props.call(QStringLiteral("Get"), interface, name);
    return r.isValid() ? r.value() : QVariant();
}

const QString nmService = QStringLiteral("org.freedesktop.NetworkManager");
const QString serviceUp = QStringLiteral("org.freedesktop.UPower");
} // namespace

SystemState::SystemState(const QString &sysRoot, bool useDBus, QObject *parent)
    : QObject(parent)
    , m_sysRoot(sysRoot)
    , m_useDBus(useDBus)
{
    m_clock.setSingleShot(true);
    connect(&m_clock, &QTimer::timeout, this, &SystemState::updateTime);
    updateTime();

    connect(&m_reading, &QTimer::timeout, this, &SystemState::refresh);
    m_reading.start(readIntervalMs);

    if (m_useDBus) {
        // Reage na hora a mudanças; a leitura periódica cobre o resto.
        auto bus = QDBusConnection::systemBus();
        bus.connect(nmService, QStringLiteral("/org/freedesktop/NetworkManager"), QStringLiteral("org.freedesktop.NetworkManager"),
                    QStringLiteral("StateChanged"), this, SLOT(refresh()));
        bus.connect(serviceUp, QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                    QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
    }
    refresh();
}

SystemState *SystemState::instance()
{
    static SystemState *single = new SystemState(QStringLiteral("/sys"), true, nullptr);
    return single;
}

SystemState *SystemState::create(QQmlEngine *, QJSEngine *)
{
    auto *e = instance();
    QJSEngine::setObjectOwnership(e, QJSEngine::CppOwnership);
    return e;
}

void SystemState::updateTime()
{
    const QDateTime now = QDateTime::currentDateTime();
    const QString newOne = now.toString(QStringLiteral("HH:mm"));
    if (newOne != m_time) {
        m_time = newOne;
        emit timeChanged();
    }
    // Acorda logo depois da virada do minuto.
    const QTime t = now.time();
    m_clock.start((60 - t.second()) * 1000 - t.msec() + 50);
}

void SystemState::refresh()
{
    updateNetwork();
    if (!m_useDBus || !batteryFromUPower())
        batteryFromSys();
}

void SystemState::setNetwork(Network network, int sig, const QString &name)
{
    if (network == m_network && sig == m_signal && name == m_networkName)
        return;
    m_network = network;
    m_signal = sig;
    m_networkName = name;
    emit networkChanged();
}

void SystemState::setBattery(bool present, int percentage, bool loading)
{
    if (present == m_batteryPresent && percentage == m_battery && loading == m_loading)
        return;
    m_batteryPresent = present;
    m_battery = percentage;
    m_loading = loading;
    emit batteryChanged();
}

int SystemState::wifiFromNetworkManager(int *sig, bool *cableNm, QString *name)
{
    const QString base = QStringLiteral("/org/freedesktop/NetworkManager");
    const QVariant type = dbusProperty(nmService, base, nmService, QStringLiteral("PrimaryConnectionType"));
    if (!type.isValid())
        return -1; // NetworkManager ausente
    const QString t = type.toString();
    *cableNm = t == QLatin1String("802-3-ethernet");
    const auto connection = dbusProperty(nmService, base, nmService, QStringLiteral("PrimaryConnection")).value<QDBusObjectPath>();
    if (!t.isEmpty())
        *name = dbusProperty(nmService, connection.path(), nmService + QStringLiteral(".Connection.Active"), QStringLiteral("Id")).toString();
    if (t != QLatin1String("802-11-wireless"))
        return 0;
    *sig = 0;
    const auto ap = dbusProperty(nmService, connection.path(), nmService + QStringLiteral(".Connection.Active"),
                                QStringLiteral("SpecificObject")).value<QDBusObjectPath>();
    if (!ap.path().isEmpty() && ap.path() != QLatin1String("/"))
        *sig = dbusProperty(nmService, ap.path(), nmService + QStringLiteral(".AccessPoint"), QStringLiteral("Strength")).toInt();
    return 1;
}

void SystemState::updateNetwork()
{
    bool cableNm = false;
    int sig = 0;
    QString name, interface;
    const int wifiNm = m_useDBus ? wifiFromNetworkManager(&sig, &cableNm, &name) : -1;
    if (cableNm)
        setNetwork(Cable, 0, name.isEmpty() ? QStringLiteral("Cabo") : name);
    else if (cableConnectedFromSys(&interface))
        setNetwork(Cable, 0, QStringLiteral("Cabo (%1)").arg(interface));
    else if (wifiNm == 1)
        setNetwork(Wifi, sig, name);
    else if (wifiNm == -1 && wifiConnectedFromSys())
        setNetwork(Wifi, 0, QStringLiteral("Wi-Fi"));
    else
        setNetwork(NoNetwork, 0);
}

bool SystemState::batteryFromUPower()
{
    const QString path = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
    const QString iface = QStringLiteral("org.freedesktop.UPower.Device");
    const QVariant present = dbusProperty(serviceUp, path, iface, QStringLiteral("IsPresent"));
    if (!present.isValid())
        return false; // UPower ausente
    const int pct = qRound(dbusProperty(serviceUp, path, iface, QStringLiteral("Percentage")).toDouble());
    const uint currentState = dbusProperty(serviceUp, path, iface, QStringLiteral("State")).toUInt();
    // 1 = carregando, 4 = carga completa (na tomada)
    setBattery(present.toBool(), pct, currentState == 1 || currentState == 4);
    return true;
}

bool SystemState::cableConnectedFromSys(QString *interface) const
{
    const QDir dir(m_sysRoot + QStringLiteral("/class/net"));
    for (const QString &name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(name);
        // Placa física (tem "device"), sem "wireless", com link de verdade.
        if (!QFileInfo::exists(base + QStringLiteral("/device")) || QFileInfo::exists(base + QStringLiteral("/wireless")))
            continue;
        if (readFile(base + QStringLiteral("/operstate")) == QLatin1String("up")
            && readFile(base + QStringLiteral("/carrier")) != QLatin1String("0")) {
            if (interface)
                *interface = name;
            return true;
        }
    }
    return false;
}

bool SystemState::wifiConnectedFromSys() const
{
    const QDir dir(m_sysRoot + QStringLiteral("/class/net"));
    for (const QString &name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(name);
        if (QFileInfo::exists(base + QStringLiteral("/wireless"))
            && readFile(base + QStringLiteral("/operstate")) == QLatin1String("up"))
            return true;
    }
    return false;
}

void SystemState::batteryFromSys()
{
    const QDir dir(m_sysRoot + QStringLiteral("/class/power_supply"));
    for (const QString &name : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(name);
        if (readFile(base + QStringLiteral("/type")) != QLatin1String("Battery"))
            continue;
        if (readFile(base + QStringLiteral("/present")) == QLatin1String("0"))
            continue;
        const int pct = readFile(base + QStringLiteral("/capacity")).toInt();
        const QString status = readFile(base + QStringLiteral("/status"));
        setBattery(true, pct, status == QLatin1String("Charging") || status == QLatin1String("Full"));
        return;
    }
    setBattery(false, 0, false);
}

QString SystemState::language() const
{
    const QLocale l = QLocale::system();
    QString language = l.nativeLanguageName();
    if (!language.isEmpty())
        language[0] = language[0].toUpper();
    const QString country = l.nativeTerritoryName();
    return country.isEmpty() ? language : QStringLiteral("%1 (%2)").arg(language, country);
}

QString SystemState::clockTimezone() const
{
    const QTimeZone timezone = QTimeZone::systemTimeZone();
    const QDateTime now = QDateTime::currentDateTime();
    const int seg = timezone.offsetFromUtc(now);
    const QString offset = QStringLiteral("UTC%1%2:%3")
                                     .arg(seg < 0 ? QLatin1Char('-') : QLatin1Char('+'))
                                     .arg(qAbs(seg) / 3600, 2, 10, QLatin1Char('0'))
                                     .arg((qAbs(seg) % 3600) / 60, 2, 10, QLatin1Char('0'));
    // "America/Sao_Paulo" -> "Sao Paulo"
    QString city = QString::fromUtf8(timezone.id()).section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' '));
    return QStringLiteral("(%1) %2").arg(offset, city);
}

void SystemState::power(const QString &method)
{
    m_lastPower = method;
    if (qEnvironmentVariableIntValue("LBLAUNCH_NO_POWER"))
        return;
    // Assíncrono: o agente do polkit está neste mesmo processo e pode precisar
    // mostrar o cartão de senha (ex.: outro usuário com sessão aberta).
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                                              QStringLiteral("org.freedesktop.login1.Manager"), method);
    msg << true; // interactive
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, 120000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, method](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<> r = *w;
        if (r.isError()) {
            qWarning() << "logind" << method << r.error().message();
            emit powerFailed(method == QLatin1String("Reboot") ? QStringLiteral("Não foi possível reiniciar o computador.")
                                                                 : QStringLiteral("Não foi possível desligar o computador."));
        }
    });
}
