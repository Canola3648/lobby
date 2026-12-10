// TesteConexao: o "Testar conexão" de Configurações > Internet, em etapas:
//   1. conexão com a internet (DNS + TCP, o teste do Internet);
//   2. endereço IP global e tipo de NAT, por STUN (UDP) em dois servidores
//      públicos: o mesmo endereço/porta nos dois = mapeamento independente
//      do destino (bom para jogar online e para conexões diretas);
//   3. velocidade de download e de envio, com os arquivos de teste públicos
//      do speed.cloudflare.com (no máximo ~6 s cada).
// Cada valor vazio quer dizer "ainda medindo"; "-" quer dizer que falhou.
// LBLAUNCH_FAKE_CONNECTION_TEST=1 (testes) preenche valores fixos sem rede.
#pragma once

#include <QElapsedTimer>
#include <QHostAddress>
#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QNetworkAccessManager;
class QNetworkReply;
class QQmlEngine;
class QTimer;
class QUdpSocket;

class ConnectionTest : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isRunning READ isRunning NOTIFY changed)
    Q_PROPERTY(bool done READ done NOTIFY changed)
    Q_PROPERTY(QString connection READ connection NOTIFY changed)
    Q_PROPERTY(QString ipGlobal READ ipGlobal NOTIFY changed)
    Q_PROPERTY(QString natType READ natType NOTIFY changed)
    Q_PROPERTY(QString download READ download NOTIFY changed)
    Q_PROPERTY(QString upload READ upload NOTIFY changed)

public:
    explicit ConnectionTest(QObject *parent);
    static ConnectionTest *instance();
    static ConnectionTest *create(QQmlEngine *, QJSEngine *);

    bool isRunning() const { return m_isRunning; }
    bool done() const { return m_done; }
    QString connection() const { return m_connection; }
    QString ipGlobal() const { return m_ip; }
    QString natType() const { return m_nat; }
    QString download() const { return m_download; }
    QString upload() const { return m_upload; }

    Q_INVOKABLE void launch();
    Q_INVOKABLE void cancel();

    // "20,5 Mbps" a partir de bytes e milissegundos (públicas para os testes).
    static QString speed(qint64 bytes, qint64 ms);
    // Tipo de NAT pelas duas respostas do STUN.
    static QString classifyNat(bool responded, bool localAddress, bool samePort);

signals:
    void changed();

private:
    void stunStep();
    void stunResponse();
    void stunEnd();
    void downloadStep();
    void uploadStep();
    void finish();

    bool m_isRunning = false;
    bool m_done = false;
    QString m_connection, m_ip, m_nat, m_download, m_upload;
    int m_generation = 0; // descarta respostas de um teste cancelado

    QNetworkAccessManager *m_network = nullptr;
    QPointer<QNetworkReply> m_response;
    QElapsedTimer m_clock;
    qint64 m_bytes = 0;

    QUdpSocket *m_udp = nullptr;
    QTimer *m_stunTimer = nullptr;
    QByteArray m_transactions[2];
    QHostAddress m_servers[2];
    quint16 m_serverPorts[2] = { 0, 0 };
    QHostAddress m_mapped[2];
    quint16 m_mappedPort[2] = { 0, 0 };
    int m_stunAttempts = 0;
};
