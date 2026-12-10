// Performance profiles: a fake power-profiles-daemon on the session D-Bus (the
// test runs inside dbus-run-session).
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QTest>

#include "performance.h"

namespace {
const QString service = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
const QString path = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
using ProfilesList = QList<QVariantMap>;
} // namespace
Q_DECLARE_METATYPE(ProfilesList)

// Answers GetAll/Set of org.freedesktop.DBus.Properties like ppd.
class FakePpd : public QDBusVirtualObject
{
public:
    QString isActive = QStringLiteral("balanced");
    QStringList profiles { QStringLiteral("performance"), QStringLiteral("balanced"), QStringLiteral("power-saver") };

    QString introspect(const QString &) const override { return {}; }

    QVariantMap all() const
    {
        ProfilesList list;
        for (const QString &p : profiles)
            list << QVariantMap { { QStringLiteral("Profile"), p }, { QStringLiteral("Driver"), QStringLiteral("placeholder") } };
        return { { QStringLiteral("ActiveProfile"), isActive }, { QStringLiteral("Profiles"), QVariant::fromValue(list) } };
    }

    bool handleMessage(const QDBusMessage &m, const QDBusConnection &c) override
    {
        if (m.member() == QLatin1String("GetAll")) {
            c.send(m.createReply(QVariant::fromValue(all())));
            return true;
        }
        if (m.member() == QLatin1String("Set")) {
            const QString newOne = m.arguments().value(2).value<QDBusVariant>().variant().toString();
            if (!profiles.contains(newOne)) {
                c.send(m.createErrorReply(QStringLiteral("org.freedesktop.DBus.Error.InvalidArgs"), QStringLiteral("profile")));
                return true;
            }
            isActive = newOne;
            c.send(m.createReply());
            auto sig = QDBusMessage::createSignal(path, QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("PropertiesChanged"));
            sig << service << QVariantMap { { QStringLiteral("ActiveProfile"), isActive } } << QStringList();
            c.send(sig);
            return true;
        }
        return false;
    }
};

class TstPerformance : public QObject
{
    Q_OBJECT
private slots:
    void initTestCase()
    {
        qDBusRegisterMetaType<ProfilesList>();
        if (!QDBusConnection::sessionBus().isConnected())
            QSKIP("no session D-Bus");
    }

    void noServiceHides()
    {
        Performance d(QDBusConnection::sessionBus(), nullptr);
        QVERIFY(!d.isAvailable());
        d.next(); // does nothing and does not hang
        QCOMPARE(d.profile(), QString());
    }

    void withService()
    {
        auto bus = QDBusConnection::sessionBus();
        FakePpd ppd;
        QVERIFY(bus.registerVirtualObject(path, &ppd));
        QVERIFY(bus.registerService(service));

        Performance d(bus, nullptr);
        QTRY_VERIFY(d.isAvailable());
        // Order from the most economical to the fastest, with English names.
        QCOMPARE(d.profiles(), (QStringList { QStringLiteral("power-saver"), QStringLiteral("balanced"), QStringLiteral("performance") }));
        QCOMPARE(d.profile(), QStringLiteral("balanced"));
        QCOMPARE(d.profileName(), QStringLiteral("Balanced"));

        d.next();
        QCOMPARE(d.profile(), QStringLiteral("performance")); // shows right away
        QTRY_COMPARE(ppd.isActive, QStringLiteral("performance"));
        d.next();
        QTRY_COMPARE(ppd.isActive, QStringLiteral("power-saver"));
        QCOMPARE(d.profileName(), QStringLiteral("Power saver"));

        // Changed from outside (another program): follows through
        // PropertiesChanged.
        ppd.isActive = QStringLiteral("balanced");
        auto sig = QDBusMessage::createSignal(path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"));
        sig << service << QVariantMap { { QStringLiteral("ActiveProfile"), ppd.isActive } } << QStringList();
        bus.send(sig);
        QTRY_COMPARE(d.profile(), QStringLiteral("balanced"));

        // The service went away: the option disappears.
        QVERIFY(bus.unregisterService(service));
        QTRY_VERIFY(!d.isAvailable());
        bus.unregisterObject(path);
    }
};

QTEST_GUILESS_MAIN(TstPerformance)
#include "tst_performance.moc"
