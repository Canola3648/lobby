// Barra de status sem NetworkManager/UPower: leitura de um /sys falso.
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "systemstate.h"

namespace {
void write(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(content + '\n');
}
} // namespace

class TstSystemState : public QObject
{
    Q_OBJECT
private slots:
    void nothingConnected()
    {
        QTemporaryDir sys;
        write(sys.filePath("class/net/lo/operstate"), "unknown");
        SystemState e(sys.path(), false, nullptr);
        QCOMPARE(e.network(), SystemState::NoNetwork);
        QVERIFY(!e.batteryPresent());
        QCOMPARE(e.time(), QDateTime::currentDateTime().toString("HH:mm"));
    }

    void cableBeatsWifi()
    {
        QTemporaryDir sys;
        write(sys.filePath("class/net/wlan0/operstate"), "up");
        write(sys.filePath("class/net/wlan0/wireless/x"), "");
        SystemState e(sys.path(), false, nullptr);
        QCOMPARE(e.network(), SystemState::Wifi);
        write(sys.filePath("class/net/enp2s0/operstate"), "up");
        write(sys.filePath("class/net/enp2s0/device/x"), "");
        write(sys.filePath("class/net/enp2s0/carrier"), "1");
        e.refresh();
        QCOMPARE(e.network(), SystemState::Cable);
        // Cabo solto: volta para o Wi-Fi.
        write(sys.filePath("class/net/enp2s0/carrier"), "0");
        e.refresh();
        QCOMPARE(e.network(), SystemState::Wifi);
    }

    void battery()
    {
        QTemporaryDir sys;
        write(sys.filePath("class/power_supply/AC/type"), "Mains");
        write(sys.filePath("class/power_supply/BAT0/type"), "Battery");
        write(sys.filePath("class/power_supply/BAT0/capacity"), "38");
        write(sys.filePath("class/power_supply/BAT0/status"), "Discharging");
        SystemState e(sys.path(), false, nullptr);
        QVERIFY(e.batteryPresent());
        QCOMPARE(e.battery(), 38);
        QVERIFY(!e.loading());
        write(sys.filePath("class/power_supply/BAT0/status"), "Charging");
        e.refresh();
        QVERIFY(e.loading());
    }
};

QTEST_GUILESS_MAIN(TstSystemState)
#include "tst_systemstate.moc"
