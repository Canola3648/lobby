// SystemState: time, network and battery for the status bar.
//
// Network comes from NetworkManager and battery from UPower (via QtDBus).
// Without these services, it reads directly from /sys (useful on minimal Debian
// and in the tests).
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class SystemState : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString time READ time NOTIFY timeChanged)
    Q_PROPERTY(Network network READ network NOTIFY networkChanged)
    Q_PROPERTY(int wifiSignal READ wifiSignal NOTIFY networkChanged)
    Q_PROPERTY(bool batteryPresent READ batteryPresent NOTIFY batteryChanged)
    Q_PROPERTY(int battery READ battery NOTIFY batteryChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY batteryChanged)
    // Texts for the first boot ("what was detected in the system").
    Q_PROPERTY(QString networkName READ networkName NOTIFY networkChanged)
    Q_PROPERTY(QString language READ language CONSTANT)
    Q_PROPERTY(QString clockTimezone READ clockTimezone CONSTANT)

public:
    enum Network { NoNetwork, Cable, Wifi };
    Q_ENUM(Network)

    // sysRoot: replaces /sys in the tests. useDBus: false in the tests.
    SystemState(const QString &sysRoot, bool useDBus, QObject *parent);

    static SystemState *instance();
    static SystemState *create(QQmlEngine *, QJSEngine *);

    QString time() const { return m_time; }
    Network network() const { return m_network; }
    int wifiSignal() const { return m_signal; }
    bool batteryPresent() const { return m_batteryPresent; }
    int battery() const { return m_battery; }
    bool loading() const { return m_loading; }
    QString networkName() const { return m_networkName; }
    QString language() const;
    QString clockTimezone() const;

    Q_INVOKABLE void refresh();
    // Turns the computer off or restarts it through logind (PowerOff/Reboot,
    // with polkit asking if needed). LBLAUNCH_NO_POWER=1 (tests) only records
    // the request in lastPower, without turning anything off.
    Q_INVOKABLE void powerOffComputer() { power(QStringLiteral("PowerOff")); }
    Q_INVOKABLE void restartComputer() { power(QStringLiteral("Reboot")); }
    Q_INVOKABLE QString lastPower() const { return m_lastPower; }
    // Reads the time again (also after changing the time zone).
    void updateTime();

signals:
    void powerFailed(const QString &message);
    void timeChanged();
    void networkChanged();
    void batteryChanged();

private:
    void power(const QString &method);
    void setNetwork(Network network, int sig, const QString &name = {});
    void setBattery(bool present, int percentage, bool loading);

    // Network: cable has priority. The cable comes from /sys (works even with
    // the interface outside NetworkManager); Wi-Fi and signal, from
    // NetworkManager.
    bool cableConnectedFromSys(QString *interface = nullptr) const;
    bool wifiConnectedFromSys() const;
    // -1 = NetworkManager missing; 0 = no active Wi-Fi; 1 = Wi-Fi active (signal in
    // *signal).
    int wifiFromNetworkManager(int *sig, bool *cableNm, QString *name);
    bool batteryFromUPower();
    void updateNetwork();
    void batteryFromSys();

    QString m_sysRoot;
    bool m_useDBus;
    QTimer m_clock;
    QTimer m_reading;

    QString m_time;
    Network m_network = NoNetwork;
    int m_signal = 0;
    bool m_batteryPresent = false;
    int m_battery = 0;
    bool m_loading = false;
    QString m_networkName;
    QString m_lastPower;
};
