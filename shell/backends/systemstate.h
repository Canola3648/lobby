// EstadoSistema: hora, rede e bateria para a barra de status.
//
// Rede vem do NetworkManager e bateria do UPower (via QtDBus). Sem esses
// serviços, lê direto de /sys (útil em Debian mínima e nos testes).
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
    // Textos para o primeiro boot ("o que foi detectado no sistema").
    Q_PROPERTY(QString networkName READ networkName NOTIFY networkChanged)
    Q_PROPERTY(QString language READ language CONSTANT)
    Q_PROPERTY(QString clockTimezone READ clockTimezone CONSTANT)

public:
    enum Network { NoNetwork, Cable, Wifi };
    Q_ENUM(Network)

    // raizSys: troca /sys nos testes. usarDBus: falso nos testes.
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
    // Desliga ou reinicia o computador pelo logind (PowerOff/Reboot, com o
    // polkit perguntando se precisar). LBLAUNCH_NO_POWER=1 (testes) só
    // anota o pedido em ultimaEnergia, sem desligar nada.
    Q_INVOKABLE void powerOffComputer() { power(QStringLiteral("PowerOff")); }
    Q_INVOKABLE void restartComputer() { power(QStringLiteral("Reboot")); }
    Q_INVOKABLE QString lastPower() const { return m_lastPower; }
    // Relê a hora (também depois de mudar o fuso).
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

    // Rede: cabo tem prioridade. O cabo vem do /sys (funciona mesmo com a
    // interface fora do NetworkManager); o Wi-Fi e o sinal, do NetworkManager.
    bool cableConnectedFromSys(QString *interface = nullptr) const;
    bool wifiConnectedFromSys() const;
    // -1 = NetworkManager ausente; 0 = sem Wi-Fi ativo; 1 = Wi-Fi ativo (sinal em *sinal).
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
