// TesteConexao: o "Testar conexão" de Configurações > Internet, em etapas:
//   1. conexão com a internet (DNS + TCP, o teste do Internet);
//   2. endereço IP global e tipo de NAT, por STUN (UDP) em dois servidores
//      públicos: o mesmo endereço/porta nos dois = mapeamento independente
//      do destino (bom para jogar online e para conexões diretas);
//   3. velocidade de download e de envio, com os arquivos de teste públicos
//      do speed.cloudflare.com (no máximo ~6 s cada).
// Cada valor vazio quer dizer "ainda medindo"; "-" quer dizer que falhou.
// LBLAUNCH_TESTE_CONEXAO_FALSO=1 (testes) preenche valores fixos sem rede.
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

class TesteConexao : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool rodando READ rodando NOTIFY mudou)
    Q_PROPERTY(bool concluido READ concluido NOTIFY mudou)
    Q_PROPERTY(QString conexao READ conexao NOTIFY mudou)
    Q_PROPERTY(QString ipGlobal READ ipGlobal NOTIFY mudou)
    Q_PROPERTY(QString tipoNat READ tipoNat NOTIFY mudou)
    Q_PROPERTY(QString download READ download NOTIFY mudou)
    Q_PROPERTY(QString envio READ envio NOTIFY mudou)

public:
    explicit TesteConexao(QObject *parent);
    static TesteConexao *instancia();
    static TesteConexao *create(QQmlEngine *, QJSEngine *);

    bool rodando() const { return m_rodando; }
    bool concluido() const { return m_concluido; }
    QString conexao() const { return m_conexao; }
    QString ipGlobal() const { return m_ip; }
    QString tipoNat() const { return m_nat; }
    QString download() const { return m_download; }
    QString envio() const { return m_envio; }

    Q_INVOKABLE void iniciar();
    Q_INVOKABLE void cancelar();

    // "20,5 Mbps" a partir de bytes e milissegundos (públicas para os testes).
    static QString velocidade(qint64 bytes, qint64 ms);
    // Tipo de NAT pelas duas respostas do STUN.
    static QString classificarNat(bool respondeu, bool enderecoLocal, bool mesmaPorta);

signals:
    void mudou();

private:
    void etapaStun();
    void stunResposta();
    void stunFim();
    void etapaDownload();
    void etapaEnvio();
    void terminar();

    bool m_rodando = false;
    bool m_concluido = false;
    QString m_conexao, m_ip, m_nat, m_download, m_envio;
    int m_geracao = 0; // descarta respostas de um teste cancelado

    QNetworkAccessManager *m_rede = nullptr;
    QPointer<QNetworkReply> m_resposta;
    QElapsedTimer m_relogio;
    qint64 m_bytes = 0;

    QUdpSocket *m_udp = nullptr;
    QTimer *m_tempoStun = nullptr;
    QByteArray m_transacoes[2];
    QHostAddress m_servidores[2];
    quint16 m_portasServidor[2] = { 0, 0 };
    QHostAddress m_mapeado[2];
    quint16 m_portaMapeada[2] = { 0, 0 };
    int m_tentativasStun = 0;
};
