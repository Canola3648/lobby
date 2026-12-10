// Serviço online contra dois termchatd de verdade em modo direto (sem Tor):
// conectar com a chave guardada, ID LB- derivado da chave, pedido de amizade, aceitar,
// presença e mensagem com acentos. O caminho do termchatd vem do CMake.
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

    // Pedido cru (a porta do modo direto não faz parte da interface do Social).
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
        // O perfil (Usuario) nunca deve ir para o ~/.config de verdade.
        qputenv("XDG_CONFIG_HOME", m_dir.filePath(QStringLiteral("config")).toUtf8());
        // A chave do cofre também fica na pasta do teste.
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
        QCOMPARE(Social::shortId(QStringLiteral("f90c").repeated(16)), id); // sempre o mesmo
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
            connect(s, &Social::failed, this, [](const QString &m) { qWarning() << "falhou:" << m; });
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        QTRY_COMPARE(b.currentState(), QStringLiteral("locked"));
        QVERIFY(!a.vaultExists());

        // Primeira vez cria o cofre e a chave (só o usuário lê), sem senha.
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

        // Trancar e conectar de novo: abre sozinho com a mesma chave.
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::vaultKey(false), key);
        const QString oldId = a.myKey();

        // Chave que não abre o cofre (ex.: cofre antigo, criado com a senha do
        // Linux): nunca pede senha; cria "lobby-2" e fica online com ele.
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

        // Sem o arquivo da chave: o mesmo, "lobby-3".
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        QVERIFY(QFile::remove(Social::keyFile()));
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::profileInUse(), QStringLiteral("lobby-3"));
        // E daí em diante abre o "lobby-3" sozinho.
        a.exit();
        QTRY_COMPARE(a.currentState(), QStringLiteral("locked"));
        a.connectTo();
        QVERIFY(enteredA.wait(15000));
        QCOMPARE(Social::profileInUse(), QStringLiteral("lobby-3"));

        QSignalSpy enteredB(&b, &Social::signedIn);
        b.connectTo();
        QVERIFY(enteredB.wait(15000));
        QTRY_COMPARE(b.currentState(), QStringLiteral("online"));

        // Ana pede; Bia recebe o pedido e aceita.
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

        // Mensagem com acento e quebra de linha chega igual e entra no histórico.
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

        // Bia sai: Ana vê a amiga offline.
        b.exit();
        QTRY_VERIFY_WITH_TIMEOUT(!a.friends().first().toMap().value(QStringLiteral("online")).toBool(), 15000);
    }
};

QTEST_GUILESS_MAIN(TstSocial)
#include "tst_social.moc"
