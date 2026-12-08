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

class EstadoSistema : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString hora READ hora NOTIFY horaChanged)
    Q_PROPERTY(Rede rede READ rede NOTIFY redeChanged)
    Q_PROPERTY(int sinalWifi READ sinalWifi NOTIFY redeChanged)
    Q_PROPERTY(bool bateriaPresente READ bateriaPresente NOTIFY bateriaChanged)
    Q_PROPERTY(int bateria READ bateria NOTIFY bateriaChanged)
    Q_PROPERTY(bool carregando READ carregando NOTIFY bateriaChanged)

public:
    enum Rede { SemRede, Cabo, Wifi };
    Q_ENUM(Rede)

    // raizSys: troca /sys nos testes. usarDBus: falso nos testes.
    EstadoSistema(const QString &raizSys, bool usarDBus, QObject *parent);

    static EstadoSistema *instancia();
    static EstadoSistema *create(QQmlEngine *, QJSEngine *);

    QString hora() const { return m_hora; }
    Rede rede() const { return m_rede; }
    int sinalWifi() const { return m_sinal; }
    bool bateriaPresente() const { return m_bateriaPresente; }
    int bateria() const { return m_bateria; }
    bool carregando() const { return m_carregando; }

    Q_INVOKABLE void atualizar();

signals:
    void horaChanged();
    void redeChanged();
    void bateriaChanged();

private:
    void atualizarHora();
    void definirRede(Rede rede, int sinal);
    void definirBateria(bool presente, int percentual, bool carregando);

    // Rede: cabo tem prioridade. O cabo vem do /sys (funciona mesmo com a
    // interface fora do NetworkManager); o Wi-Fi e o sinal, do NetworkManager.
    bool caboConectadoPeloSys() const;
    bool wifiConectadoPeloSys() const;
    // -1 = NetworkManager ausente; 0 = sem Wi-Fi ativo; 1 = Wi-Fi ativo (sinal em *sinal).
    int wifiPeloNetworkManager(int *sinal, bool *caboNm);
    bool bateriaPeloUPower();
    void atualizarRede();
    void bateriaPeloSys();

    QString m_raizSys;
    bool m_usarDBus;
    QTimer m_relogio;
    QTimer m_leitura;

    QString m_hora;
    Rede m_rede = SemRede;
    int m_sinal = 0;
    bool m_bateriaPresente = false;
    int m_bateria = 0;
    bool m_carregando = false;
};
