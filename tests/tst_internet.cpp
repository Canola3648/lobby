// Leitura da rota padrão (/proc/net/route) do backend Internet.
#include <QTest>
#include "internet.h"
#include "redes.h"
#include "testeconexao.h"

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
    void dns()
    {
        const QString conf = QStringLiteral("# NetworkManager\nsearch lan\nnameserver fe80::1%wlp2s0\n"
                                            "nameserver 192.168.15.1\nnameserver 127.0.0.53\nnameserver 8.8.8.8\n");
        QCOMPARE(Internet::servidoresDns(conf),
                 QStringList({ QStringLiteral("192.168.15.1"), QStringLiteral("8.8.8.8"), QStringLiteral("fe80::1") }));
        QVERIFY(Internet::servidoresDns(QStringLiteral("nameserver 127.0.0.53\n")).isEmpty());
    }
    void bandaECanal()
    {
        QCOMPARE(Redes::banda(2427), QStringLiteral("2,4 GHz"));
        QCOMPARE(Redes::canal(2427), 4);
        QCOMPARE(Redes::canal(2484), 14);
        QCOMPARE(Redes::banda(5180), QStringLiteral("5 GHz"));
        QCOMPARE(Redes::canal(5180), 36);
        QCOMPARE(Redes::banda(5955), QStringLiteral("6 GHz"));
        QCOMPARE(Redes::canal(5955), 1);
    }
    void velocidadeENat()
    {
        QCOMPARE(TesteConexao::velocidade(25'000'000, 10'000), QStringLiteral("20,0 Mbps"));
        QCOMPARE(TesteConexao::velocidade(100'000'000, 4'000), QStringLiteral("200 Mbps"));
        QCOMPARE(TesteConexao::velocidade(0, 1000), QStringLiteral("-"));
        QCOMPARE(TesteConexao::classificarNat(false, false, false), QStringLiteral("Bloqueado"));
        QCOMPARE(TesteConexao::classificarNat(true, true, false), QStringLiteral("Aberto (sem NAT)"));
        QCOMPARE(TesteConexao::classificarNat(true, false, true), QStringLiteral("Normal"));
        QCOMPARE(TesteConexao::classificarNat(true, false, false), QStringLiteral("Restrito"));
    }
};

QTEST_GUILESS_MAIN(TstInternet)
#include "tst_internet.moc"
