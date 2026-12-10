// Redes: Wi-Fi pelo NetworkManager (lista de redes, conectar, esquecer) e
// o rádio sem fio (usado pelo modo avião). Sem placa Wi-Fi, "wifiDisponivel"
// fica false e a interface mostra só o cabo.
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
    // Redes salvas no NetworkManager, mesmo fora do alcance ("Redes registradas"):
    // os mesmos campos de "redes" + emAlcance (sinal 0 quando fora).
    Q_PROPERTY(QVariantList savedNetworks READ savedNetworks NOTIFY changed)
    // Rede em uso: { banda: "2,4 GHz", canal, sinal } (vazio sem Wi-Fi).
    Q_PROPERTY(QVariantMap wifiDetails READ wifiDetails NOTIFY changed)
    // Segurança da rede Wi-Fi em uso ("" se não houver).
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
    // Rede salva: ativa. Nova: cria com a senha (vazia para rede aberta).
    Q_INVOKABLE void connectTo(const QString &ssid, const QString &password);
    Q_INVOKABLE void forget(const QString &ssid);
    Q_INVOKABLE void disconnectFrom();

    // Para os testes: texto da segurança pelos flags do ponto de acesso.
    static QString describeSecurity(uint flags, uint wpa, uint rsn, bool *supported = nullptr);
    // Frequência (MHz) em banda ("2,4 GHz", "5 GHz", "6 GHz") e canal.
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
