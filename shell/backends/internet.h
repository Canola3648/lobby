// Internet: details of the current connection (Settings > Internet) and the
// connection test. The network type and the Wi-Fi name come from SystemState.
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
    // Resolves a name and opens a TCP connection; answers with testFinished.
    Q_INVOKABLE void testConnection();

    // For the tests: reads the default route from any /proc/net/route.
    static void defaultRoute(const QString &content, QString *interface, QString *gateway);
    // DNS servers from a resolv.conf (IPv4 first; without resolved's 127.0.0.53).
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
