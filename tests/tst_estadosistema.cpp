// Barra de status sem NetworkManager/UPower: leitura de um /sys falso.
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "estadosistema.h"

namespace {
void escrever(const QString &caminho, const QByteArray &conteudo)
{
    QDir().mkpath(QFileInfo(caminho).path());
    QFile f(caminho);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(conteudo + '\n');
}
} // namespace

class TstEstadoSistema : public QObject
{
    Q_OBJECT
private slots:
    void semNadaConectado()
    {
        QTemporaryDir sys;
        escrever(sys.filePath("class/net/lo/operstate"), "unknown");
        EstadoSistema e(sys.path(), false, nullptr);
        QCOMPARE(e.rede(), EstadoSistema::SemRede);
        QVERIFY(!e.bateriaPresente());
        QCOMPARE(e.hora(), QDateTime::currentDateTime().toString("HH:mm"));
    }

    void caboGanhaDoWifi()
    {
        QTemporaryDir sys;
        escrever(sys.filePath("class/net/wlan0/operstate"), "up");
        escrever(sys.filePath("class/net/wlan0/wireless/x"), "");
        EstadoSistema e(sys.path(), false, nullptr);
        QCOMPARE(e.rede(), EstadoSistema::Wifi);
        escrever(sys.filePath("class/net/enp2s0/operstate"), "up");
        escrever(sys.filePath("class/net/enp2s0/device/x"), "");
        escrever(sys.filePath("class/net/enp2s0/carrier"), "1");
        e.atualizar();
        QCOMPARE(e.rede(), EstadoSistema::Cabo);
        // Cabo solto: volta para o Wi-Fi.
        escrever(sys.filePath("class/net/enp2s0/carrier"), "0");
        e.atualizar();
        QCOMPARE(e.rede(), EstadoSistema::Wifi);
    }

    void bateria()
    {
        QTemporaryDir sys;
        escrever(sys.filePath("class/power_supply/AC/type"), "Mains");
        escrever(sys.filePath("class/power_supply/BAT0/type"), "Battery");
        escrever(sys.filePath("class/power_supply/BAT0/capacity"), "38");
        escrever(sys.filePath("class/power_supply/BAT0/status"), "Discharging");
        EstadoSistema e(sys.path(), false, nullptr);
        QVERIFY(e.bateriaPresente());
        QCOMPARE(e.bateria(), 38);
        QVERIFY(!e.carregando());
        escrever(sys.filePath("class/power_supply/BAT0/status"), "Charging");
        e.atualizar();
        QVERIFY(e.carregando());
    }
};

QTEST_GUILESS_MAIN(TstEstadoSistema)
#include "tst_estadosistema.moc"
