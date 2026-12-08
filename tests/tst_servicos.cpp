// Partes dos backends de serviços que não dependem do sistema: leitura do
// wpctl/pw-dump, segurança do Wi-Fi, tipo de dispositivo Bluetooth e brilho
// por um /sys de mentira.
#include <QTemporaryDir>
#include <QTest>

#include "audio.h"
#include "bluetooth.h"
#include "brilho.h"
#include "redes.h"
#include "sistema.h"

class TstServicos : public QObject
{
    Q_OBJECT
private slots:
    void volume()
    {
        int v = -1;
        bool mudo = true;
        QVERIFY(Audio::lerVolume(QStringLiteral("Volume: 0.40\n"), &v, &mudo));
        QCOMPARE(v, 40);
        QVERIFY(!mudo);
        QVERIFY(Audio::lerVolume(QStringLiteral("Volume: 1.00 [MUTED]\n"), &v, &mudo));
        QCOMPARE(v, 100);
        QVERIFY(mudo);
        QVERIFY(!Audio::lerVolume(QStringLiteral("Could not connect to PipeWire"), &v, &mudo));
    }
    void saidas()
    {
        const QByteArray json = R"([
          {"id": 30, "type": "PipeWire:Interface:Metadata", "metadata": [
            {"subject": 0, "key": "default.audio.sink", "type": "Spa:String:JSON", "value": {"name": "hdmi"}}]},
          {"id": 41, "type": "PipeWire:Interface:Node", "info": {"props": {"media.class": "Audio/Sink", "node.name": "analog", "node.description": "Áudio interno"}}},
          {"id": 42, "type": "PipeWire:Interface:Node", "info": {"props": {"media.class": "Audio/Source", "node.name": "mic"}}},
          {"id": 43, "type": "PipeWire:Interface:Node", "info": {"props": {"media.class": "Audio/Sink", "node.name": "hdmi", "node.description": "HDMI"}}}
        ])";
        int atual = -1;
        const QVariantList l = Audio::lerSaidas(json, &atual);
        QCOMPARE(l.size(), 2);
        QCOMPARE(l[0].toMap().value("nome").toString(), QStringLiteral("Áudio interno"));
        QCOMPARE(l[1].toMap().value("id").toInt(), 43);
        QCOMPARE(atual, 1);
    }
    void segurancaWifi()
    {
        bool ok = false;
        QCOMPARE(Redes::descreverSeguranca(1, 0, 0x188, &ok), QStringLiteral("WPA2-PSK"));
        QVERIFY(ok);
        QCOMPARE(Redes::descreverSeguranca(1, 0, 0x588, &ok), QStringLiteral("WPA3-SAE"));
        QCOMPARE(Redes::descreverSeguranca(1, 0x108, 0, &ok), QStringLiteral("WPA-PSK"));
        QCOMPARE(Redes::descreverSeguranca(1, 0, 0x288, &ok), QStringLiteral("WPA2-Enterprise"));
        QVERIFY(!ok);
        QCOMPARE(Redes::descreverSeguranca(1, 0, 0, &ok), QStringLiteral("WEP"));
        QCOMPARE(Redes::descreverSeguranca(0, 0, 0, &ok), QStringLiteral("Aberta"));
    }
    void tipoBluetooth()
    {
        QCOMPARE(Bluetooth::tipoDoDispositivo(QStringLiteral("audio-headset"), 0), QStringLiteral("audio"));
        QCOMPARE(Bluetooth::tipoDoDispositivo(QStringLiteral("input-gaming"), 0), QStringLiteral("controle"));
        QCOMPARE(Bluetooth::tipoDoDispositivo(QString(), 0x240404), QStringLiteral("audio"));   // fone
        QCOMPARE(Bluetooth::tipoDoDispositivo(QString(), 0x002508), QStringLiteral("controle")); // gamepad
        QCOMPARE(Bluetooth::tipoDoDispositivo(QStringLiteral("phone"), 0x5a020c), QStringLiteral("outro"));
    }
    void sistemaLeDoTimedated()
    {
        // Só onde o systemd-timedated existe (máquina de desenvolvimento).
        Sistema s(nullptr);
        if (s.fuso().isEmpty())
            QSKIP("sem timedated");
        QVERIFY(s.fuso().contains(QLatin1Char('/')));
        QVERIFY(!s.apelidoAparelho().isEmpty());
        QCOMPARE(Sistema::descreverFuso(QStringLiteral("America/Sao_Paulo")), QStringLiteral("(UTC-03:00) Sao Paulo"));
    }
    void brilho()
    {
        QTemporaryDir sys;
        QVERIFY(sys.isValid());
        const QString base = sys.path() + QStringLiteral("/class/backlight/");
        auto escrever = [](const QString &arquivo, const QByteArray &v) {
            QFile f(arquivo);
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(v);
        };
        QDir().mkpath(base + QStringLiteral("acpi_video0"));
        QDir().mkpath(base + QStringLiteral("intel_backlight"));
        escrever(base + QStringLiteral("acpi_video0/type"), "firmware\n");
        escrever(base + QStringLiteral("acpi_video0/max_brightness"), "10\n");
        escrever(base + QStringLiteral("acpi_video0/brightness"), "5\n");
        escrever(base + QStringLiteral("intel_backlight/type"), "raw\n");
        escrever(base + QStringLiteral("intel_backlight/max_brightness"), "1000\n");
        escrever(base + QStringLiteral("intel_backlight/brightness"), "250\n");
        Brilho b(sys.path(), nullptr);
        QVERIFY(b.disponivel());
        QCOMPARE(b.dispositivo(), QStringLiteral("acpi_video0")); // firmware ganha de raw
        QCOMPARE(b.valor(), 50);

        QTemporaryDir vazio;
        Brilho semTela(vazio.path(), nullptr);
        QVERIFY(!semTela.disponivel());
    }
};

QTEST_GUILESS_MAIN(TstServicos)
#include "tst_servicos.moc"
