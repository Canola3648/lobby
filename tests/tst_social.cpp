// Online service against two real termchatd in direct mode (without Tor): connect with
// the stored key, LB- ID derived from the key, friend request, accept, presence and a
// message with accents. The termchatd path comes from CMake.
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QLocalSocket>
#include <QJsonDocument>
#include <QJsonObject>

#include "social.h"
#include "user.h"

class TstSocial : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QList<QProcess *> m_daemons;

    QString startDaemon(const QString &name)
    {
        const QString sock = m_dir.filePath(name + QStringLiteral(".sock"));
        auto *p = new QProcess(this);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("HOME"), m_dir.filePath(name));
        p->setProcessEnvironment(env);
        p->setProcessChannelMode(QProcess::ForwardedErrorChannel);
        p->start(QStringLiteral(LBLAUNCH_TERMCHATD), { QStringLiteral("--teste-direto"), QStringLiteral("--socket"), sock });
        if (!p->waitForStarted())
            return QString();
        m_daemons << p;
        for (int i = 0; i < 100 && !QFile::exists(sock); ++i)
            QTest::qWait(50);
        return QFile::exists(sock) ? sock : QString();
    }

    // Raw request (the direct mode port is not part of the Social interface).
    static bool directPort(const QString &sock, const QString &contact, int port)
    {
        QLocalSocket s;
        s.connectToServer(sock);
        if (!s.waitForConnected(2000))
            return false;
        const QJsonObject q { { QStringLiteral("id"), 1 }, { QStringLiteral("op"), QStringLiteral("_direct_port") },
                              { QStringLiteral("contact"), contact }, { QStringLiteral("port"), port } };
        s.write(QJsonDocument(q).toJson(QJsonDocument::Compact) + '\n');
        while (s.waitForReadyRead(3000)) {
            while (s.canReadLine()) {
                const QJsonObject r = QJsonDocument::fromJson(s.readLine()).object();
                if (r.value(QStringLiteral("id")).toInt() == 1)
                    return r.value(QStringLiteral("ok")).toBool();
            }
        }
        return false;
    }

private slots:
    void initTestCase()
    {
        // The profile (User) must never go to the real ~/.config.
        qputenv("XDG_CONFIG_HOME", m_dir.filePath(QStringLiteral("config")).toUtf8());
        // The vault key also stays in the test folder.
        qputenv("XDG_DATA_HOME", m_dir.filePath(QStringLiteral("savedData")).toUtf8());
    }

    void cleanupTestCase()
    {
        for (QProcess *p : std::as_const(m_daemons)) {
            p->terminate();
            p->waitForFinished(3000);
        }
    }

    void shortId()
    {
        const QString id = Social::shortId(QStringLiteral("f90c").repeated(16));
        QVERIFY(QRegularExpression(QStringLiteral("^LB-\\d{4}-\\d{4}-\\d{4}$")).match(id).hasMatch());
        QCOMPARE(Social::shortId(QStringLiteral("f90c").repeated(16)), id); // always the same
        QVERIFY(Social::shortId(QStringLiteral("f90d").repeated(16)) != id);
        QVERIFY(Social::shortId(QString()).isEmpty());
    }

    void noDaemon()
    {
        Social s(nullptr, m_dir.filePath(QStringLiteral("nada.sock")));
        QTest::qWait(200);
        QCOMPARE(s.currentState(), QStringLiteral("noService"));
        QVERIFY(!s.isAvailable());
    }

    void friendshipAndMessage()
    {
        const QString sa = startDaemon(QStringLiteral("ana")), sb = startDaemon(QStringLiteral("bia"));
        QVERIFY(!sa.isEmpty() && !sb.isEmpty());
        Social a(nullptr, sa), b(nullptr, sb);
        for (Social *s : { &a, &b })
            connect(s, &Social::failed, this, [](const QString &m) { qWarning() << "failed:" << m; });
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        QTRY_COMPARE(b.currentState(), QStringLiteral("locked"));
        QVERIFY(!a.vaultExists());

        // The first time creates the vault and the key (only the user can read
        // it), without a password.
        QVERIFY(!QFile::exists(Social::keyFile()));
        QCOMPARE(Social::profileInUse(), QStringLiteral("lobby"));
        QSignalSpy enteredA(&a, &Social::signedIn);
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QVERIFY(a.vaultExists());
        QTRY_COMPARE(a.currentState(), QStringLiteral("online"));
        QVERIFY(a.myId().startsWith(QStringLiteral("tc1:")));
        QCOMPARE(User::instance()->userId(), Social::shortId(a.myKey()));
        const QString key = Social::vaultKey(false);
        QCOMPARE(key.size(), 43);
        const auto others = QFile::ReadGroup | QFile::WriteGroup | QFile::ExeGroup | QFile::ReadOther | QFile::WriteOther | QFile::ExeOther;
        QCOMPARE(QFile::permissions(Social::keyFile()) & others, QFileDevice::Permissions());
        QCOMPARE(QFile::permissions(QFileInfo(Social::keyFile()).absolutePath()) & others, QFileDevice::Permissions());

        // Lock and connect again: opens on its own with the same key.
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::vaultKey(false), key);
        const QString oldId = a.myKey();

        // A key that does not open the vault (e.g. an old vault, created with
        // the Linux password): never asks for a password; creates "lobby-2" and
        // goes online with it.
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        {
            QFile f(Social::keyFile());
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(43, 'x'));
        }
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::profileInUse(), QStringLiteral("lobby-2"));
        QVERIFY(a.myKey() != oldId);
        QTRY_COMPARE(a.currentState(), QStringLiteral("online"));

        // Without the key file: the same, "lobby-3".
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        QVERIFY(QFile::remove(Social::keyFile()));
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::profileInUse(), QStringLiteral("lobby-3"));
        // And from then on it opens "lobby-3" on its own.
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::profileInUse(), QStringLiteral("lobby-3"));

        QSignalSpy enteredB(&b, &Social::signedIn);
        b.connectTo();
        QVERIFY(enteredB.wait(15000));
        QTRY_COMPARE(b.currentState(), QStringLiteral("online"));

        // Ana asks; Bia gets the request and accepts.
        QSignalSpy currentRequest(&b, &Social::requestReceived);
        a.addFriend(b.myId(), QStringLiteral("Bia"), QStringLiteral("hi, it's Ana"));
        QTRY_COMPARE(a.requests().size(), 1);
        QVERIFY(directPort(sa, b.myKey(), b.directPort()));
        QVERIFY(currentRequest.wait(15000));
        QTRY_COMPARE(b.requests().size(), 1);
        QCOMPARE(b.requests().first().toMap().value(QStringLiteral("currentState")).toString(), QStringLiteral("pending_in"));
        QVERIFY(directPort(sb, a.myKey(), a.directPort()));
        b.accept(a.myKey());
        QTRY_COMPARE_WITH_TIMEOUT(a.friends().size(), 1, 15000);
        QTRY_VERIFY_WITH_TIMEOUT(a.friends().first().toMap().value(QStringLiteral("online")).toBool(), 15000);
        QVERIFY(a.requests().isEmpty());

        // A message with accents and a line break arrives the same and goes into
        // the history.
        QSignalSpy received(&b, &Social::receivedMessage);
        a.send(b.myKey(), QStringLiteral("Hello, Bia!\nShall we play? ❤"));
        QVERIFY(received.wait(15000));
        QCOMPARE(received.last().at(0).toString(), a.myKey());
        QCOMPARE(received.last().at(2).toString(), QStringLiteral("Hello, Bia!\nShall we play? ❤"));
        QTRY_COMPARE(b.unread(), 1);
        QSignalSpy history(&b, &Social::historyArrived);
        b.requestHistory(a.myKey());
        QVERIFY(history.wait(5000));
        const QVariantList msgs = history.last().at(1).toList();
        QCOMPARE(msgs.size(), 1);
        QVERIFY(!msgs.first().toMap().value(QStringLiteral("my")).toBool());
        b.markRead(a.myKey());
        QTRY_COMPARE(b.unread(), 0);

        // Bia leaves: Ana sees her friend offline.
        b.exit();
        QTRY_VERIFY_WITH_TIMEOUT(!a.friends().first().toMap().value(QStringLiteral("online")).toBool(), 15000);
    }
};

QTEST_GUILESS_MAIN(TstSocial)
#include "tst_social.moc"
