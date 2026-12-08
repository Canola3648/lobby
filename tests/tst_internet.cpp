// Leitura da rota padrão (/proc/net/route) do backend Internet.
#include <QTest>
#include "internet.h"

class TstInternet : public QObject
{
    Q_OBJECT
private slots:
    void rotaPadrao()
    {
        const QString tabela = QStringLiteral(
            "Iface\tDestination\tGateway \tFlags\tRefCnt\tUse\tMetric\tMask\t\tMTU\tWindow\tIRTT\n"
            "wlan0\t00000000\t0101A8C0\t0003\t0\t0\t600\t00000000\t0\t0\t0\n"
            "enp2s0\t00000000\t0100A8C0\t0003\t0\t0\t100\t00000000\t0\t0\t0\n"
            "enp2s0\t0000A8C0\t00000000\t0001\t0\t0\t100\t00FFFFFF\t0\t0\t0\n");
        QString iface, gw;
        Internet::rotaPadrao(tabela, &iface, &gw);
        QCOMPARE(iface, QStringLiteral("enp2s0")); // menor métrica ganha
        QCOMPARE(gw, QStringLiteral("192.168.0.1"));
    }
    void semRota()
    {
        QString iface = QStringLiteral("x"), gw = QStringLiteral("y");
        Internet::rotaPadrao(QStringLiteral("Iface\tDestination\n"), &iface, &gw);
        QVERIFY(iface.isEmpty());
        QVERIFY(gw.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TstInternet)
#include "tst_internet.moc"
