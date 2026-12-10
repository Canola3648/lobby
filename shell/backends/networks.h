// Networks: Wi-Fi through NetworkManager (list of networks, connect, forget)
// and the wireless radio (used by airplane mode). Without a Wi-Fi card, Wi-Fi
// stays unavailable and the interface only shows the cable.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Networks : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool wifiAvailable READ wifiAvailable NOTIFY changed)
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY changed)
    // [{ ssid, sinal (0..100), seguranca ("WPA2-PSK"...), protegida, conectada, salva, suportada }]
    Q_PROPERTY(QVariantList networks READ networks NOTIFY changed)
    // Networks saved in NetworkManager, even out of range ("Registered networks"):
    // the same fields as the network list + inRange (signal 0 when out of range).
    Q_PROPERTY(QVariantList savedNetworks READ savedNetworks NOTIFY changed)
    // Network in use: { band: "2.4 GHz", channel, signal } (empty without
    // Wi-Fi).
    Q_PROPERTY(QVariantMap wifiDetails READ wifiDetails NOTIFY changed)
    // Security of the Wi-Fi network in use ("" if there is none).
    Q_PROPERTY(QString currentSecurity READ currentSecurity NOTIFY changed)
    Q_PROPERTY(bool connecting READ connecting NOTIFY connectingChanged)

public:
    explicit Networks(QObject *parent);
    static Networks *instance();
    static Networks *create(QQmlEngine *, QJSEngine *);

    bool wifiAvailable() const { return !m_device.isEmpty(); }
    bool wifiEnabled() const { return m_wifiEnabled; }
    QVariantList networks() const { return m_networks; }
    QVariantList savedNetworks() const { return m_saved; }
    QVariantMap wifiDetails() const { return m_wifiDetails; }
    QString currentSecurity() const { return m_currentSecurity; }
    bool connecting() const { return m_connecting; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void search();
    Q_INVOKABLE void enableWifi(bool isOn);
    // Saved network: activates it. New one: creates it with the password (empty
    // for an open network).
    Q_INVOKABLE void connectTo(const QString &ssid, const QString &password);
    Q_INVOKABLE void forget(const QString &ssid);
    Q_INVOKABLE void disconnectFrom();

    // For the tests: security text from the access point flags.
    static QString describeSecurity(uint flags, uint wpa, uint rsn, bool *supported = nullptr);
    // Frequency (MHz) to band ("2.4 GHz", "5 GHz", "6 GHz") and channel.
    static QString bandOf(uint mhz);
    static int channel(uint mhz);

signals:
    void changed();
    void connectingChanged();
    void connectionDone(bool ok, const QString &message);

private slots:
    void activationState(uint currentState, uint reason);

private:
    QString savedPath(const QString &ssid) const;
    void finishConnection(bool ok, const QString &message);

    QString m_device;
    bool m_wifiEnabled = false;
    QVariantList m_networks;
    QVariantList m_saved;
    QVariantMap m_wifiDetails;
    QString m_currentSecurity;
    bool m_connecting = false;
    QString m_activation;
    QString m_ssidConnecting;
};
