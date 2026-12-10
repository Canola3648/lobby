// ConnectionTest: the "Test connection" in Settings > Internet, in steps:
//   1. connection to the internet (DNS + TCP, the Internet test);
//   2. global IP address and NAT type, through STUN (UDP) on two public
//      servers: the same address/port on both = destination-independent
//      mapping (good for online play and direct connections);
//   3. download and upload speed, with the public test files from
//      speed.cloudflare.com (at most ~6 s each).
// Each empty value means "still measuring"; "-" means it failed.
// LBLAUNCH_FAKE_CONNECTION_TEST=1 (tests) fills in fixed values without network.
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

    // "20.5 Mbps" from bytes and milliseconds (public for the tests).
    static QString speed(qint64 bytes, qint64 ms);
    // NAT type from the two STUN answers.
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
    int m_generation = 0; // discards answers from a cancelled test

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
