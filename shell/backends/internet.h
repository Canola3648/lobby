// Internet: detalhes da conexão atual (Configurações > Internet) e o teste
// de conexão. O tipo de rede e o nome do Wi-Fi vêm do EstadoSistema.
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Internet : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString interfaceAtual READ interfaceAtual NOTIFY detalhesChanged)
    Q_PROPERTY(QString enderecoIp READ enderecoIp NOTIFY detalhesChanged)
    Q_PROPERTY(QString enderecoMac READ enderecoMac NOTIFY detalhesChanged)
    Q_PROPERTY(QString gateway READ gateway NOTIFY detalhesChanged)
    Q_PROPERTY(QString mascara READ mascara NOTIFY detalhesChanged)
    Q_PROPERTY(QString dnsPrimario READ dnsPrimario NOTIFY detalhesChanged)
    Q_PROPERTY(QString dnsSecundario READ dnsSecundario NOTIFY detalhesChanged)
    Q_PROPERTY(bool testando READ testando NOTIFY testandoChanged)

public:
    explicit Internet(QObject *parent);
    static Internet *instancia();
    static Internet *create(QQmlEngine *, QJSEngine *);

    QString interfaceAtual() const { return m_interface; }
    QString enderecoIp() const { return m_ip; }
    QString enderecoMac() const { return m_mac; }
    QString gateway() const { return m_gateway; }
    QString mascara() const { return m_mascara; }
    QString dnsPrimario() const { return m_dns.value(0); }
    QString dnsSecundario() const { return m_dns.value(1); }
    bool testando() const { return m_testando; }

    Q_INVOKABLE void atualizar();
    // Resolve um nome e abre uma conexão TCP; responde com testeConcluido.
    Q_INVOKABLE void testarConexao();

    // Para os testes: lê a rota padrão de um /proc/net/route qualquer.
    static void rotaPadrao(const QString &conteudo, QString *interface, QString *gateway);
    // Servidores DNS de um resolv.conf (IPv4 primeiro; sem o 127.0.0.53 do resolved).
    static QStringList servidoresDns(const QString &conteudo);

signals:
    void detalhesChanged();
    void testandoChanged();
    void testeConcluido(bool ok, const QString &mensagem);

private:
    QString m_interface, m_ip, m_mac, m_gateway, m_mascara;
    QStringList m_dns;
    bool m_testando = false;
};
