#include "testeconexao.h"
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
const char *const servidoresStun[2] = { "stun.l.google.com", "stun.cloudflare.com" };
const quint16 portasStun[2] = { 19302, 3478 };
const quint32 cookieStun = 0x2112A442;

const char *const urlDownload = "https://speed.cloudflare.com/__down?bytes=25000000";
const char *const urlEnvio = "https://speed.cloudflare.com/__up";
const int tamanhoEnvio = 10 * 1000 * 1000;
const int limiteMedicaoMs = 6000;
const QString falhou = QStringLiteral("-");
} // namespace

TesteConexao::TesteConexao(QObject *parent)
    : QObject(parent)
{
}

TesteConexao *TesteConexao::instancia()
{
    static TesteConexao *unico = new TesteConexao(nullptr);
    return unico;
}

TesteConexao *TesteConexao::create(QQmlEngine *, QJSEngine *)
{
    auto *t = instancia();
    QJSEngine::setObjectOwnership(t, QJSEngine::CppOwnership);
    return t;
}

QString TesteConexao::velocidade(qint64 bytes, qint64 ms)
{
    if (bytes <= 0 || ms <= 0)
        return falhou;
    const double mbps = bytes * 8.0 / (ms / 1000.0) / 1e6;
    return QLocale(QLocale::Portuguese, QLocale::Brazil).toString(mbps, 'f', mbps >= 100 ? 0 : 1) + QStringLiteral(" Mbps");
}

QString TesteConexao::classificarNat(bool respondeu, bool enderecoLocal, bool mesmaPorta)
{
    if (!respondeu)
        return QStringLiteral("Bloqueado");
    if (enderecoLocal)
        return QStringLiteral("Aberto (sem NAT)");
    return mesmaPorta ? QStringLiteral("Normal") : QStringLiteral("Restrito");
}

void TesteConexao::iniciar()
{
    if (m_rodando)
        return;
    ++m_geracao;
    m_rodando = true;
    m_concluido = false;
    m_conexao.clear();
    m_ip.clear();
    m_nat.clear();
    m_download.clear();
    m_envio.clear();
    emit mudou();

    if (qEnvironmentVariableIntValue("LBLAUNCH_TESTE_CONEXAO_FALSO")) {
        QTimer::singleShot(300, this, [this, g = m_geracao] {
            if (g != m_geracao) return;
            m_conexao = QStringLiteral("Estabelecida");
            m_ip = QStringLiteral("203.0.113.7");
            m_nat = classificarNat(true, false, true);
            m_download = velocidade(25'000'000, 9'756);
            m_envio = velocidade(10'000'000, 3'162);
            terminar();
        });
        return;
    }

    // Etapa 1: o teste simples do Internet (DNS + TCP).
    auto *i = Internet::instancia();
    auto conexao = std::make_shared<QMetaObject::Connection>();
    *conexao = connect(i, &Internet::testeConcluido, this, [this, conexao, g = m_geracao](bool ok, const QString &mensagem) {
        disconnect(*conexao);
        if (g != m_geracao) return;
        if (!ok) {
            m_conexao = mensagem.section(QLatin1Char('\n'), 0, 0);
            m_ip = m_nat = m_download = m_envio = falhou;
            terminar();
            return;
        }
        m_conexao = QStringLiteral("Estabelecida");
        emit mudou();
        etapaStun();
    });
    if (i->testando())
        return; // o resultado do teste em andamento serve
    i->testarConexao();
}

void TesteConexao::cancelar()
{
    if (!m_rodando)
        return;
    ++m_geracao;
    if (m_resposta)
        m_resposta->abort();
    if (m_udp)
        m_udp->close();
    if (m_tempoStun)
        m_tempoStun->stop();
    m_rodando = false;
    emit mudou();
}

// --- STUN ---------------------------------------------------------------------

void TesteConexao::etapaStun()
{
    if (!m_udp) {
        m_udp = new QUdpSocket(this);
        connect(m_udp, &QUdpSocket::readyRead, this, &TesteConexao::stunResposta);
        m_tempoStun = new QTimer(this);
        m_tempoStun->setSingleShot(true);
        connect(m_tempoStun, &QTimer::timeout, this, [this] {
            // Reenvia uma vez (UDP pode perder pacote); depois encerra a etapa.
            if (++m_tentativasStun < 3) {
                for (int s = 0; s < 2; ++s)
                    if (!m_servidores[s].isNull() && m_portaMapeada[s] == 0)
                        m_udp->writeDatagram(m_transacoes[s], m_servidores[s], m_portasServidor[s]);
                m_tempoStun->start(1000);
            } else {
                stunFim();
            }
        });
    }
    m_udp->close();
    m_udp->bind(QHostAddress::AnyIPv4, 0);
    m_tentativasStun = 0;
    for (int s = 0; s < 2; ++s) {
        m_servidores[s].clear();
        m_mapeado[s].clear();
        m_portaMapeada[s] = 0;
        m_portasServidor[s] = portasStun[s];
        // Pedido de "binding": tipo 0x0001, sem atributos, cookie e 12 bytes de transação.
        QByteArray p(20, 0);
        qToBigEndian<quint16>(0x0001, p.data());
        qToBigEndian<quint32>(cookieStun, p.data() + 4);
        for (int b = 8; b < 20; ++b)
            p[b] = char(QRandomGenerator::global()->bounded(256));
        m_transacoes[s] = p;
        const int g = m_geracao;
        QHostInfo::lookupHost(QString::fromLatin1(servidoresStun[s]), this, [this, s, g](const QHostInfo &info) {
            if (g != m_geracao) return;
            for (const QHostAddress &a : info.addresses()) {
                if (a.protocol() == QAbstractSocket::IPv4Protocol) {
                    m_servidores[s] = a;
                    m_udp->writeDatagram(m_transacoes[s], a, m_portasServidor[s]);
                    break;
                }
            }
        });
    }
    m_tempoStun->start(1000);
}

void TesteConexao::stunResposta()
{
    while (m_udp->hasPendingDatagrams()) {
        const QByteArray d = m_udp->receiveDatagram().data();
        if (d.size() < 20 || qFromBigEndian<quint16>(d.constData()) != 0x0101
            || qFromBigEndian<quint32>(d.constData() + 4) != cookieStun)
            continue;
        int s = -1;
        for (int i = 0; i < 2; ++i)
            if (d.mid(8, 12) == m_transacoes[i].mid(8, 12))
                s = i;
        if (s < 0)
            continue;
        // Atributos: XOR-MAPPED-ADDRESS (0x0020) ou MAPPED-ADDRESS (0x0001), IPv4.
        int pos = 20;
        while (pos + 4 <= d.size()) {
            const quint16 tipo = qFromBigEndian<quint16>(d.constData() + pos);
            const quint16 tam = qFromBigEndian<quint16>(d.constData() + pos + 2);
            const char *v = d.constData() + pos + 4;
            if (pos + 4 + tam > d.size())
                break;
            if ((tipo == 0x0020 || tipo == 0x0001) && tam >= 8 && v[1] == 0x01) {
                quint16 porta = qFromBigEndian<quint16>(v + 2);
                quint32 ip = qFromBigEndian<quint32>(v + 4);
                if (tipo == 0x0020) {
                    porta ^= quint16(cookieStun >> 16);
                    ip ^= cookieStun;
                }
                m_mapeado[s] = QHostAddress(ip);
                m_portaMapeada[s] = porta;
                if (tipo == 0x0020)
                    break;
            }
            pos += 4 + ((tam + 3) & ~3);
        }
    }
    if (m_portaMapeada[0] && m_portaMapeada[1]) {
        m_tempoStun->stop();
        stunFim();
    }
}

void TesteConexao::stunFim()
{
    if (!m_rodando)
        return;
    m_udp->close();
    const int s = m_portaMapeada[0] ? 0 : m_portaMapeada[1] ? 1 : -1;
    if (s < 0) {
        m_ip = falhou;
        m_nat = classificarNat(false, false, false);
    } else {
        m_ip = m_mapeado[s].toString();
        const bool local = QNetworkInterface::allAddresses().contains(m_mapeado[s]);
        // Com só uma resposta não dá para comparar: conta como mesma porta.
        const bool mesma = !(m_portaMapeada[0] && m_portaMapeada[1])
                           || (m_portaMapeada[0] == m_portaMapeada[1] && m_mapeado[0] == m_mapeado[1]);
        m_nat = classificarNat(true, local, mesma);
    }
    emit mudou();
    etapaDownload();
}

// --- Velocidade ---------------------------------------------------------------

void TesteConexao::etapaDownload()
{
    if (!m_rede)
        m_rede = new QNetworkAccessManager(this);
    QNetworkRequest pedido{ QUrl(QString::fromLatin1(urlDownload)) };
    pedido.setAttribute(QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork);
    m_resposta = m_rede->get(pedido);
    m_bytes = 0;
    m_relogio.start();
    const int g = m_geracao;
    QNetworkReply *r = m_resposta;
    // Rede parada (sem dados chegando): corta mesmo assim.
    QTimer::singleShot(limiteMedicaoMs + 1000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QNetworkReply::readyRead, this, [this, r] {
        m_bytes += r->readAll().size(); // não guarda nada na memória
        if (m_relogio.elapsed() > limiteMedicaoMs)
            r->abort();
    });
    connect(r, &QNetworkReply::finished, this, [this, r, g] {
        r->deleteLater();
        if (g != m_geracao) return;
        const bool cortado = r->error() == QNetworkReply::OperationCanceledError;
        if (r->error() != QNetworkReply::NoError && !cortado)
            qWarning() << "Teste de conexão: download falhou:" << r->errorString() << m_bytes;
        m_download = (r->error() == QNetworkReply::NoError || cortado) ? velocidade(m_bytes, m_relogio.elapsed()) : falhou;
        emit mudou();
        etapaEnvio();
    });
}

void TesteConexao::etapaEnvio()
{
    QNetworkRequest pedido{ QUrl(QString::fromLatin1(urlEnvio)) };
    pedido.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/octet-stream"));
    // No HTTP/2 o Qt não avisa o progresso do envio aos poucos.
    pedido.setAttribute(QNetworkRequest::Http2AllowedAttribute, false);
    m_resposta = m_rede->post(pedido, QByteArray(tamanhoEnvio, 'x'));
    m_bytes = 0;
    m_relogio.start();
    const int g = m_geracao;
    QNetworkReply *r = m_resposta;
    QTimer::singleShot(limiteMedicaoMs + 1000, r, [r] { if (r->isRunning()) r->abort(); });
    connect(r, &QNetworkReply::uploadProgress, this, [this, r](qint64 enviados, qint64) {
        // Ao cortar, o Qt ainda avisa (0, 0): fica o maior valor visto.
        m_bytes = qMax(m_bytes, enviados);
        if (m_relogio.elapsed() > limiteMedicaoMs)
            r->abort();
    });
    connect(r, &QNetworkReply::finished, this, [this, r, g] {
        r->deleteLater();
        if (g != m_geracao) return;
        const bool cortado = r->error() == QNetworkReply::OperationCanceledError;
        if (r->error() == QNetworkReply::NoError)
            m_bytes = tamanhoEnvio; // tudo enviado
        else if (!cortado)
            qWarning() << "Teste de conexão: envio falhou:" << r->errorString() << m_bytes;
        m_envio = (r->error() == QNetworkReply::NoError || cortado) ? velocidade(m_bytes, m_relogio.elapsed()) : falhou;
        terminar();
    });
}

void TesteConexao::terminar()
{
    m_rodando = false;
    m_concluido = true;
    emit mudou();
}
