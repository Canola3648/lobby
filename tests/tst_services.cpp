// Partes dos backends de serviços que não dependem do sistema: leitura do
// wpctl/pw-dump, segurança do Wi-Fi, tipo de dispositivo Bluetooth e brilho
// por um /sys de mentira.
#include <QTemporaryDir>
#include <QTest>

#include "audio.h"
#include "bluetooth.h"
#include "brightness.h"
#include "networks.h"
#include "system.h"

class TstServices : public QObject
{
    Q_OBJECT
private slots:
    void volume()
    {
        int v = -1;
        bool mute = true;
        QVERIFY(Audio::readVolume(QStringLiteral("Volume: 0.40\n"), &v, &mute));
        QCOMPARE(v, 40);
        QVERIFY(!mute);
        QVERIFY(Audio::readVolume(QStringLiteral("Volume: 1.00 [MUTED]\n"), &v, &mute));
        QCOMPARE(v, 100);
        QVERIFY(mute);
        QVERIFY(!Audio::readVolume(QStringLiteral("Could not connect to PipeWire"), &v, &mute));
    }
    void outputs()
    {
        const QByteArray json = R"([
          {"id": 30, "type": "PipeWire:Interface:Metadata", "metadata": [
            {"subject": 0, "key": "default.audio.sink", "type": "Spa:String:JSON", "value": {"name": "hdmi"}}]},
          {"id": 41, "type": "PipeWire:Interface:Node", "info": {"props": {"media.class": "Audio/Sink", "node.name": "analog", "node.description": "Áudio interno"}}},
          {"id": 42, "type": "PipeWire:Interface:Node", "info": {"props": {"media.class": "Audio/Source", "node.name": "mic"}}},
          {"id": 43, "type": "PipeWire:Interface:Node", "info": {"props": {"media.class": "Audio/Sink", "node.name": "hdmi", "node.description": "HDMI"}}}
        ])";
        int current = -1;
        const QVariantList l = Audio::readOutputs(json, &current);
        QCOMPARE(l.size(), 2);
        QCOMPARE(l[0].toMap().value("name").toString(), QStringLiteral("Áudio interno"));
        QCOMPARE(l[1].toMap().value("id").toInt(), 43);
        QCOMPARE(current, 1);
    }
    void wifiSecurity()
    {
        bool ok = false;
        QCOMPARE(Networks::describeSecurity(1, 0, 0x188, &ok), QStringLiteral("WPA2-PSK"));
        QVERIFY(ok);
        QCOMPARE(Networks::describeSecurity(1, 0, 0x588, &ok), QStringLiteral("WPA3-SAE"));
        QCOMPARE(Networks::describeSecurity(1, 0x108, 0, &ok), QStringLiteral("WPA-PSK"));
        QCOMPARE(Networks::describeSecurity(1, 0, 0x288, &ok), QStringLiteral("WPA2-Enterprise"));
        QVERIFY(!ok);
        QCOMPARE(Networks::describeSecurity(1, 0, 0, &ok), QStringLiteral("WEP"));
        QCOMPARE(Networks::describeSecurity(0, 0, 0, &ok), QStringLiteral("Aberta"));
    }
    void bluetoothType()
    {
        QCOMPARE(Bluetooth::deviceType(QStringLiteral("audio-headset"), 0), QStringLiteral("audio"));
        QCOMPARE(Bluetooth::deviceType(QStringLiteral("input-gaming"), 0), QStringLiteral("controller"));
        QCOMPARE(Bluetooth::deviceType(QString(), 0x240404), QStringLiteral("audio"));   // fone
        QCOMPARE(Bluetooth::deviceType(QString(), 0x002508), QStringLiteral("controller")); // gamepad
        QCOMPARE(Bluetooth::deviceType(QStringLiteral("phone"), 0x5a020c), QStringLiteral("other"));
    }
    void systemReadsFromTimedated()
    {
        // Só onde o systemd-timedated existe (máquina de desenvolvimento).
        System s(nullptr);
        if (s.timezone().isEmpty())
            QSKIP("sem timedated");
        QVERIFY(s.timezone().contains(QLatin1Char('/')));
        QVERIFY(!s.deviceNickname().isEmpty());
        QCOMPARE(System::describeTimezone(QStringLiteral("America/Sao_Paulo")), QStringLiteral("(UTC-03:00) Sao Paulo"));
    }
    void brightness()
    {
        QTemporaryDir sys;
        QVERIFY(sys.isValid());
        const QString base = sys.path() + QStringLiteral("/class/backlight/");
        auto write = [](const QString &file, const QByteArray &v) {
            QFile f(file);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(v);
        };
        QDir().mkpath(base + QStringLiteral("acpi_video0"));
        QDir().mkpath(base + QStringLiteral("intel_backlight"));
        write(base + QStringLiteral("acpi_video0/type"), "firmware\n");
        write(base + QStringLiteral("acpi_video0/max_brightness"), "10\n");
        write(base + QStringLiteral("acpi_video0/brightness"), "5\n");
        write(base + QStringLiteral("intel_backlight/type"), "raw\n");
        write(base + QStringLiteral("intel_backlight/max_brightness"), "1000\n");
        write(base + QStringLiteral("intel_backlight/brightness"), "250\n");
        Brightness b(sys.path(), nullptr);
        QVERIFY(b.isAvailable());
        QCOMPARE(b.device(), QStringLiteral("acpi_video0")); // firmware ganha de raw
        QCOMPARE(b.value(), 50);

        QTemporaryDir empty;
        Brightness noScreen(empty.path(), nullptr);
        QVERIFY(!noScreen.isAvailable());
    }
};

QTEST_GUILESS_MAIN(TstServices)
#include "tst_services.moc"
