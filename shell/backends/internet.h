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

    Q_PROPERTY(QString currentInterface READ currentInterface NOTIFY detailsChanged)
    Q_PROPERTY(QString ipAddress READ ipAddress NOTIFY detailsChanged)
    Q_PROPERTY(QString macAddress READ macAddress NOTIFY detailsChanged)
    Q_PROPERTY(QString gateway READ gateway NOTIFY detailsChanged)
    Q_PROPERTY(QString mask READ mask NOTIFY detailsChanged)
    Q_PROPERTY(QString primaryDns READ primaryDns NOTIFY detailsChanged)
    Q_PROPERTY(QString secondaryDns READ secondaryDns NOTIFY detailsChanged)
    Q_PROPERTY(bool testing READ testing NOTIFY testingChanged)

public:
    explicit Internet(QObject *parent);
    static Internet *instance();
    static Internet *create(QQmlEngine *, QJSEngine *);

    QString currentInterface() const { return m_interface; }
    QString ipAddress() const { return m_ip; }
    QString macAddress() const { return m_mac; }
    QString gateway() const { return m_gateway; }
    QString mask() const { return m_mask; }
    QString primaryDns() const { return m_dns.value(0); }
    QString secondaryDns() const { return m_dns.value(1); }
    bool testing() const { return m_testing; }

    Q_INVOKABLE void refresh();
    // Resolve um nome e abre uma conexão TCP; responde com testeConcluido.
    Q_INVOKABLE void testConnection();

    // Para os testes: lê a rota padrão de um /proc/net/route qualquer.
    static void defaultRoute(const QString &content, QString *interface, QString *gateway);
    // Servidores DNS de um resolv.conf (IPv4 primeiro; sem o 127.0.0.53 do resolved).
    static QStringList dnsServers(const QString &content);

signals:
    void detailsChanged();
    void testingChanged();
    void doneTest(bool ok, const QString &message);

private:
    QString m_interface, m_ip, m_mac, m_gateway, m_mask;
    QStringList m_dns;
    bool m_testing = false;
};
