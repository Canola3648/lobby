// Reading the default route (/proc/net/route) of the Internet backend.
#include <QTest>
#include "internet.h"
#include "networks.h"
#include "connectiontest.h"

class TstInternet : public QObject
{
    Q_OBJECT
private slots:
    void defaultRoute()
    {
        const QString table = QStringLiteral(
            "Iface\tDestination\tGateway \tFlags\tRefCnt\tUse\tMetric\tMask\t\tMTU\tWindow\tIRTT\n"
            "wlan0\t00000000\t0101A8C0\t0003\t0\t0\t600\t00000000\t0\t0\t0\n"
            "enp2s0\t00000000\t0100A8C0\t0003\t0\t0\t100\t00000000\t0\t0\t0\n"
            "enp2s0\t0000A8C0\t00000000\t0001\t0\t0\t100\t00FFFFFF\t0\t0\t0\n");
        QString iface, gw;
        Internet::defaultRoute(table, &iface, &gw);
        QCOMPARE(iface, QStringLiteral("enp2s0")); // lowest metric wins
        QCOMPARE(gw, QStringLiteral("192.168.0.1"));
    }
    void noRoute()
    {
        QString iface = QStringLiteral("x"), gw = QStringLiteral("y");
        Internet::defaultRoute(QStringLiteral("Iface\tDestination\n"), &iface, &gw);
        QVERIFY(iface.isEmpty());
        QVERIFY(gw.isEmpty());
    }
    void dns()
    {
        const QString conf = QStringLiteral("# NetworkManager\nsearch lan\nnameserver fe80::1%wlp2s0\n"
                                            "nameserver 192.168.15.1\nnameserver 127.0.0.53\nnameserver 8.8.8.8\n");
        QCOMPARE(Internet::dnsServers(conf),
                 QStringList({ QStringLiteral("192.168.15.1"), QStringLiteral("8.8.8.8"), QStringLiteral("fe80::1") }));
        QVERIFY(Internet::dnsServers(QStringLiteral("nameserver 127.0.0.53\n")).isEmpty());
    }
    void bandAndChannel()
    {
        QCOMPARE(Networks::bandOf(2427), QStringLiteral("2.4 GHz"));
        QCOMPARE(Networks::channel(2427), 4);
        QCOMPARE(Networks::channel(2484), 14);
        QCOMPARE(Networks::bandOf(5180), QStringLiteral("5 GHz"));
        QCOMPARE(Networks::channel(5180), 36);
        QCOMPARE(Networks::bandOf(5955), QStringLiteral("6 GHz"));
        QCOMPARE(Networks::channel(5955), 1);
    }
    void speedAndNat()
    {
        QCOMPARE(ConnectionTest::speed(25'000'000, 10'000), QStringLiteral("20.0 Mbps"));
        QCOMPARE(ConnectionTest::speed(100'000'000, 4'000), QStringLiteral("200 Mbps"));
        QCOMPARE(ConnectionTest::speed(0, 1000), QStringLiteral("-"));
        QCOMPARE(ConnectionTest::classifyNat(false, false, false), QStringLiteral("Blocked"));
        QCOMPARE(ConnectionTest::classifyNat(true, true, false), QStringLiteral("Open (no NAT)"));
        QCOMPARE(ConnectionTest::classifyNat(true, false, true), QStringLiteral("Normal"));
        QCOMPARE(ConnectionTest::classifyNat(true, false, false), QStringLiteral("Restricted"));
    }
};

QTEST_GUILESS_MAIN(TstInternet)
#include "tst_internet.moc"
