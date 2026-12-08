// Perfis de desempenho: um power-profiles-daemon de mentira no D-Bus da
// sessão (o teste roda dentro de dbus-run-session).
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QTest>

#include "desempenho.h"

namespace {
const QString servico = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
const QString caminho = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
using ListaPerfis = QList<QVariantMap>;
} // namespace
Q_DECLARE_METATYPE(ListaPerfis)

// Responde GetAll/Set de org.freedesktop.DBus.Properties como o ppd.
class PpdFalso : public QDBusVirtualObject
{
public:
    QString ativo = QStringLiteral("balanced");
    QStringList perfis { QStringLiteral("performance"), QStringLiteral("balanced"), QStringLiteral("power-saver") };

    QString introspect(const QString &) const override { return {}; }

    QVariantMap tudo() const
    {
        ListaPerfis lista;
        for (const QString &p : perfis)
            lista << QVariantMap { { QStringLiteral("Profile"), p }, { QStringLiteral("Driver"), QStringLiteral("placeholder") } };
        return { { QStringLiteral("ActiveProfile"), ativo }, { QStringLiteral("Profiles"), QVariant::fromValue(lista) } };
    }

    bool handleMessage(const QDBusMessage &m, const QDBusConnection &c) override
    {
        if (m.member() == QLatin1String("GetAll")) {
            c.send(m.createReply(QVariant::fromValue(tudo())));
            return true;
        }
        if (m.member() == QLatin1String("Set")) {
            const QString novo = m.arguments().value(2).value<QDBusVariant>().variant().toString();
            if (!perfis.contains(novo)) {
                c.send(m.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.InvalidArgs"), QStringLiteral("perfil")));
                return true;
            }
            ativo = novo;
            c.send(m.createReply());
            auto sinal = QDBusMessage::createSignal(caminho, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("PropertiesChanged"));
            sinal << servico << QVariantMap { { QStringLiteral("ActiveProfile"), ativo } } << QStringList();
            c.send(sinal);
            return true;
        }
        return false;
    }
};

class TstDesempenho : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        qDBusRegisterMetaType<ListaPerfis>();
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("sem D-Bus da sessão");
    }

    void semServicoSome()
    {
        Desempenho d(QDBusConnection::sessionBus(), nullptr);
        QVERIFY(!d.disponivel());
        d.proximo(); // não faz nada nem trava
        QCOMPARE(d.perfil(), QString());
    }

    void comServico()
    {
        auto barramento = QDBusConnection::sessionBus();
        PpdFalso ppd;
        QVERIFY(barramento.registerVirtualObject(caminho, &ppd));
        QVERIFY(barramento.registerService(servico));

        Desempenho d(barramento, nullptr);
        QTRY_VERIFY(d.disponivel());
        // Ordem do mais econômico ao mais rápido, com nomes em português.
        QCOMPARE(d.perfis(), (QStringList { QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance") }));
        QCOMPARE(d.perfil(), QStringLiteral("balanced"));
        QCOMPARE(d.nomePerfil(), QStringLiteral("Equilibrado"));

        d.proximo();
        QCOMPARE(d.perfil(), QStringLiteral("performance")); // mostra na hora
        QTRY_COMPARE(ppd.ativo, QStringLiteral("performance"));
        d.proximo();
        QTRY_COMPARE(ppd.ativo, QStringLiteral("power-saver"));
        QCOMPARE(d.nomePerfil(), QStringLiteral("Economia"));

        // Mudou por fora (outro programa): acompanha pelo PropertiesChanged.
        ppd.ativo = QStringLiteral("balanced");
        auto sinal = QDBusMessage::createSignal(caminho, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"));
        sinal << servico << QVariantMap { { QStringLiteral("ActiveProfile"), ppd.ativo } } << QStringList();
        barramento.send(sinal);
        QTRY_COMPARE(d.perfil(), QStringLiteral("balanced"));

        // O serviço saiu: a opção some.
        QVERIFY(barramento.unregisterService(servico));
        QTRY_VERIFY(!d.disponivel());
        barramento.unregisterObject(caminho);
    }
};

QTEST_GUILESS_MAIN(TstDesempenho)
#include "tst_desempenho.moc"
