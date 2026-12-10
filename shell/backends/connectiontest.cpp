#include "connectiontest.h"
#include "internet.h"

#include <QDebug>
#include <QHostInfo>
#include <QJSEngine>
#include <QNetworkAccessManager>
#include <QNetworkDatagram>
#include <QNetworkInterface>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRandomGenerator>
#include <QTimer>
#include <QUdpSocket>
#include <QtEndian>

namespace {
// Servidores STUN públicos (dois de empresas diferentes, para comparar).
const char *const stunServers[2] = { "stun.l.google.com", "stun.cloudflare.com" };
const quint16 stunPorts[2] = { 19302, 3478 };
const quint32 cookieStun = 0x2112A442;

const char *const urlDownload = "https://speed.cloudflare.com/__down?bytes=25000000";
const char *const uploadUrl = "https://speed.cloudflare.com/__up";
const int uploadSize = 10 * 1000 * 1000;
const int measureLimitMs = 6000;
const QString failed = QStringLiteral("-");
} // namespace

ConnectionTest::ConnectionTest(QObject *parent)
    : QObject(parent)
{
}

ConnectionTest *ConnectionTest::instance()
{
    static ConnectionTest *single = new ConnectionTest(nullptr);
    return single;
}

ConnectionTest *ConnectionTest::create(QQmlEngine *, QJSEngine *)
{
    auto *t = instance();
    QJSEngine::setObjectOwnership(t, QJSEngine::CppOwnership);
    return t;
}

QString ConnectionTest::speed(qint64 bytes, qint64 ms)
{
    if (bytes <= 0 || ms <= 0)
        return failed;
    const double mbps = bytes * 8.0 / (ms / 1000.0) / 1e6;
    return QLocale(QLocale::Portuguese, QLocale::Brazil).toString(mbps, 'f', mbps >= 100 ? 0 : 1) + QStringLiteral(" Mbps");
}

QString ConnectionTest::classifyNat(bool responded, bool localAddress, bool samePort)
{
    if (!responded)
        return QStringLiteral("Bloqueado");
    if (localAddress)
        return QStringLiteral("Aberto (sem NAT)");
    return samePort ? QStringLiteral("Normal") : QStringLiteral("Restrito");
}

void ConnectionTest::launch()
{
    if (m_isRunning)
        return;
    ++m_generation;
    m_isRunning = true;
    m_done = false;
    m_connection.clear();
    m_ip.clear();
    m_nat.clear();
    m_download.clear();
    m_upload.clear();
    emit changed();

    if (qEnvironmentVariableIntValue("LBLAUNCH_FAKE_CONNECTION_TEST")) {
        QTimer::singleShot(300, this, [this, g = m_generation] {
            if (g != m_generation) return;
            m_connection = QStringLiteral("Estabelecida");
            m_ip = QStringLiteral("203.0.113.7");
            m_nat = classifyNat(true, false, true);
            m_download = speed(25'000'000, 9'756);
            m_upload = speed(10'000'000, 3'162);
            finish();
        });
        return;
    }

    // Etapa 1: o teste simples do Internet (DNS + TCP).
    auto *i = Internet::instance();
    auto connection = std::make_shared<QMetaObject::Connection>();
    *connection = connect(i, &Internet::doneTest, this, [this, connection, g = m_generation](bool ok, const QString &message) {
        disconnect(*connection);
        if (g != m_generation) return;
        if (!ok) {
            m_connection = message.section(QLatin1Char('\n'), 0, 0);
            m_ip = m_nat = m_download = m_upload = failed;
            finish();
            return;
        }
        m_connection = QStringLiteral("Estabelecida");
        emit changed();
        stunStep();
    });
    if (i->testing())
        return; // o resultado do teste em andamento serve
    i->testConnection();
}

void ConnectionTest::cancel()
{
    if (!m_isRunning)
        return;
    ++m_generation;
    if (m_response)
        m_response->abort();
    if (m_udp)
        m_udp->close();
    if (m_stunTimer)
        m_stunTimer->stop();
    m_isRunning = false;
    emit changed();
}

// --- STUN ---------------------------------------------------------------------

void ConnectionTest::stunStep()
{
    if (!m_udp) {
        m_udp = new QUdpSocket(this);
        connect(m_udp, &QUdpSocket::readyRead, this, &ConnectionTest::stunResponse);
        m_stunTimer = new QTimer(this);
        m_stunTimer->setSingleShot(true);
        connect(m_stunTimer, &QTimer::timeout, this, [this] {
            // Reenvia uma vez (UDP pode perder pacote); depois encerra a etapa.
            if (++m_stunAttempts < 3) {
                for (int s = 0; s < 2; ++s)
                    if (!m_servers[s].isNull() && m_mappedPort[s] == 0)
                        m_udp->writeDatagram(m_transactions[s], m_servers[s], m_serverPorts[s]);
                m_stunTimer->start(1000);
            } else {
                stunEnd();
            }
        });
    }
    m_udp->close();
    m_udp->bind(QHostAddress::AnyIPv4, 0);
    m_stunAttempts = 0;
    for (int s = 0; s < 2; ++s) {
        m_servers[s].clear();
        m_mapped[s].clear();
        m_mappedPort[s] = 0;
        m_serverPorts[s] = stunPorts[s];
        // Pedido de "binding": tipo 0x0001, sem atributos, cookie e 12 bytes de transação.
        QByteArray p(20, 0);
        qToBigEndian<quint16>(0x0001, p.data());
        qToBigEndian<quint32>(cookieStun, p.data() + 4);
        for (int b = 8; b < 20; ++b)
            p[b] = char(QRandomGenerator::global()->bounded(256));
        m_transactions[s] = p;
        const int g = m_generation;
        QHostInfo::lookupHost(QString::fromLatin1(stunServers[s]), this, [this, s, g](const QHostInfo &info) {
            if (g != m_generation) return;
            for (const QHostAddress &a : info.addresses()) {
                if (a.protocol() == QAbstractSocket::IPv4Protocol) {
                    m_servers[s] = a;
                    m_udp->writeDatagram(m_transactions[s], a, m_serverPorts[s]);
                    break;
                }
            }
        });
    }
    m_stunTimer->start(1000);
}

void ConnectionTest::stunResponse()
{
    while (m_udp->hasPendingDatagrams()) {
        const QByteArray d = m_udp->receiveDatagram().data();
        if (d.size() < 20 || qFromBigEndian<quint16>(d.constData()) != 0x0101
            || qFromBigEndian<quint32>(d.constData() + 4) != cookieStun)
            continue;
        int s = -1;
        for (int i = 0; i < 2; ++i)
            if (d.mid(8, 12) == m_transactions[i].mid(8, 12))
                s = i;
        if (s < 0)
            continue;
        // Atributos: XOR-MAPPED-ADDRESS (0x0020) ou MAPPED-ADDRESS (0x0001), IPv4.
        int pos = 20;
        while (pos + 4 <= d.size()) {
            const quint16 type = qFromBigEndian<quint16>(d.constData() + pos);
            const quint16 tam = qFromBigEndian<quint16>(d.constData() + pos + 2);
            const char *v = d.constData() + pos + 4;
            if (pos + 4 + tam > d.size())
                break;
            if ((type == 0x0020 || type == 0x0001) && tam >= 8 && v[1] == 0x01) {
                quint16 port = qFromBigEndian<quint16>(v + 2);
                quint32 ip = qFromBigEndian<quint32>(v + 4);
                if (type == 0x0020) {
                    port ^= quint16(cookieStun >> 16);
                    ip ^= cookieStun;
                }
                m_mapped[s] = QHostAddress(ip);
                m_mappedPort[s] = port;
                if (type == 0x0020)
                    break;
            }
            pos += 4 + ((tam + 3) & ~3);
        }
    }
    if (m_mappedPort[0] && m_mappedPort[1]) {
        m_stunTimer->stop();
        stunEnd();
    }
}

void ConnectionTest::stunEnd()
{
    if (!m_isRunning)
        return;
    m_udp->close();
    const int s = m_mappedPort[0] ? 0 : m_mappedPort[1] ? 1 : -1;
    if (s < 0) {
        m_ip = failed;
        m_nat = classifyNat(false, false, false);
    } else {
        m_ip = m_mapped[s].toString();
        const bool local = QNetworkInterface::allAddresses().contains(m_mapped[s]);
        // Com só uma resposta não dá para comparar: conta como mesma porta.
        const bool same = !(m_mappedPort[0] && m_mappedPort[1])
                           || (m_mappedPort[0] == m_mappedPort[1] && m_mapped[0] == m_mapped[1]);
        m_nat = classifyNat(true, local, same);
    }
    emit changed();
    downloadStep();
}

// --- Velocidade ---------------------------------------------------------------

void ConnectionTest::downloadStep()
{
    if (!m_network)
        m_network = new QNetworkAccessManager(this);
    QNetworkRequest currentRequest{ QUrl(QString::fromLatin1(urlDownload)) };
    currentRequest.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    m_response = m_network->get(currentRequest);
    m_bytes = 0;
    m_clock.start();
    const int g = m_generation;
    QNetworkReply *r = m_response;
    // Rede parada (sem dados chegando): corta mesmo assim.
    QTimer::singleShot(measureLimitMs + 1000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QNetworkReply::readyRead, this, [this, r] {
        m_bytes += r->readAll().size(); // não guarda nada na memória
        if (m_clock.elapsed() > measureLimitMs)
            r->abort();
    });
    connect(r, &QNetworkReply::finished, this, [this, r, g] {
        r->deleteLater();
        if (g != m_generation) return;
        const bool cut = r->error() == QNetworkReply::OperationCanceledError;
        if (r->error() != QNetworkReply::NoError && !cut)
            qWarning() << "Teste de conexão: download falhou:" << r->errorString() << m_bytes;
        m_download = (r->error() == QNetworkReply::NoError || cut) ? speed(m_bytes, m_clock.elapsed()) : failed;
        emit changed();
        uploadStep();
    });
}

void ConnectionTest::uploadStep()
{
    QNetworkRequest currentRequest{ QUrl(QString::fromLatin1(uploadUrl)) };
    currentRequest.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
    // No HTTP/2 o Qt não avisa o progresso do envio aos poucos.
    currentRequest.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    m_response = m_network->post(currentRequest, QByteArray(uploadSize, 'x'));
    m_bytes = 0;
    m_clock.start();
    const int g = m_generation;
    QNetworkReply *r = m_response;
    QTimer::singleShot(measureLimitMs + 1000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QNetworkReply::uploadProgress, this, [this, r](qint64 sent, qint64) {
        // Ao cortar, o Qt ainda avisa (0, 0): fica o maior valor visto.
        m_bytes = qMax(m_bytes, sent);
        if (m_clock.elapsed() > measureLimitMs)
            r->abort();
    });
    connect(r, &QNetworkReply::finished, this, [this, r, g] {
        r->deleteLater();
        if (g != m_generation) return;
        const bool cut = r->error() == QNetworkReply::OperationCanceledError;
        if (r->error() == QNetworkReply::NoError)
            m_bytes = uploadSize; // tudo enviado
        else if (!cut)
            qWarning() << "Teste de conexão: envio falhou:" << r->errorString() << m_bytes;
        m_upload = (r->error() == QNetworkReply::NoError || cut) ? speed(m_bytes, m_clock.elapsed()) : failed;
        finish();
    });
}

void ConnectionTest::finish()
{
    m_isRunning = false;
    m_done = true;
    emit changed();
}
