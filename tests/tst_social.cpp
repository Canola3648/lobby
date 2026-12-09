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
#include "usuario.h"

class TstSocial : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QList<QProcess *> m_daemons;

    QString subir(const QString &nome)
    {
        const QString sock = m_dir.filePath(nome + QStringLiteral(".sock"));
        auto *p = new QProcess(this);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("HOME"), m_dir.filePath(nome));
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
    static bool portaDireta(const QString &sock, const QString &contato, int porta)
    {
        QLocalSocket s;
        s.connectToServer(sock);
        if (!s.waitForConnected(2000))
            return false;
        const QJsonObject q { { QStringLiteral("id"), 1 }, { QStringLiteral("op"), QStringLiteral("_direct_port") },
                              { QStringLiteral("contact"), contato }, { QStringLiteral("port"), porta } };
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
        qputenv("XDG_DATA_HOME", m_dir.filePath(QStringLiteral("dados")).toUtf8());
    }

    void cleanupTestCase()
    {
        for (QProcess *p : std::as_const(m_daemons)) {
            p->terminate();
            p->waitForFinished(3000);
        }
    }

    void idCurto()
    {
        const QString id = Social::idCurto(QStringLiteral("f90c").repeated(16));
        QVERIFY(QRegularExpression(QStringLiteral("^LB-\\d{4}-\\d{4}-\\d{4}$")).match(id).hasMatch());
        QCOMPARE(Social::idCurto(QStringLiteral("f90c").repeated(16)), id); // sempre o mesmo
        QVERIFY(Social::idCurto(QStringLiteral("f90d").repeated(16)) != id);
        QVERIFY(Social::idCurto(QString()).isEmpty());
    }

    void senhaDoCofre()
    {
        QCOMPARE(Social::senhaDoCofre(QStringLiteral("12345678")), QStringLiteral("12345678"));
        QCOMPARE(Social::senhaDoCofre(QStringLiteral("1234")), QStringLiteral("lobby:1234"));
    }

    void semDaemon()
    {
        Social s(nullptr, m_dir.filePath(QStringLiteral("nada.sock")));
        QTest::qWait(200);
        QCOMPARE(s.estado(), QStringLiteral("semServico"));
        QVERIFY(!s.disponivel());
    }

    void amizadeEMensagem()
    {
        const QString sa = subir(QStringLiteral("ana")), sb = subir(QStringLiteral("bia"));
        QVERIFY(!sa.isEmpty() && !sb.isEmpty());
        Social a(nullptr, sa), b(nullptr, sb);
        for (Social *s : { &a, &b })
            connect(s, &Social::falhou, this, [](const QString &m) { qWarning() << "falhou:" << m; });
        QTRY_COMPARE(a.estado(), QStringLiteral("trancado"));
        QTRY_COMPARE(b.estado(), QStringLiteral("trancado"));
        QVERIFY(!a.cofreExiste());

        // Primeira vez cria o cofre e a chave (só o usuário lê), sem senha.
        QVERIFY(!QFile::exists(Social::arquivoDaChave()));
        QSignalSpy entrouA(&a, &Social::entrou), erradaA(&a, &Social::senhaErrada);
        a.conectar();
        QVERIFY(entrouA.wait(15000));
        QVERIFY(a.cofreExiste());
        QTRY_COMPARE(a.estado(), QStringLiteral("online"));
        QVERIFY(a.meuId().startsWith(QStringLiteral("tc1:")));
        QCOMPARE(Usuario::instancia()->idUsuario(), Social::idCurto(a.minhaChave()));
        const QString chave = Social::chaveDoCofre(false);
        QCOMPARE(chave.size(), 43);
        const auto outros = QFile::ReadGroup | QFile::WriteGroup | QFile::ExeGroup | QFile::ReadOther | QFile::WriteOther | QFile::ExeOther;
        QCOMPARE(QFile::permissions(Social::arquivoDaChave()) & outros, QFileDevice::Permissions());
        QCOMPARE(QFile::permissions(QFileInfo(Social::arquivoDaChave()).absolutePath()) & outros, QFileDevice::Permissions());

        // Trancar e conectar de novo: abre sozinho com a mesma chave.
        a.sair();
        QTRY_COMPARE(a.estado(), QStringLiteral("trancado"));
        a.conectar();
        QVERIFY(entrouA.wait(15000));
        QCOMPARE(Social::chaveDoCofre(false), chave);

        // Cofre antigo, criado com a senha do Linux (sem a chave): pede a
        // senha uma vez e passa a abrir com uma chave nova.
        a.sair();
        QTRY_COMPARE(a.estado(), QStringLiteral("trancado"));
        QVERIFY(QFile::remove(Social::arquivoDaChave()));
        QSignalSpy antiga(&a, &Social::precisaSenhaAntiga);
        a.conectar();
        QCOMPARE(antiga.count(), 1);
        a.entrarComSenhaAntiga(QStringLiteral("errada"));
        QVERIFY(erradaA.wait(15000));
        QCOMPARE(erradaA.last().at(0).toString(), QStringLiteral("A senha não confere. Tente de novo."));
        a.entrarComSenhaAntiga(chave);
        QVERIFY(entrouA.wait(15000));
        const QString nova = Social::chaveDoCofre(false);
        QVERIFY(!nova.isEmpty() && nova != chave);
        a.sair();
        QTRY_COMPARE(a.estado(), QStringLiteral("trancado"));
        a.conectar();
        QVERIFY(entrouA.wait(15000));

        // Chave que não abre o cofre (ex.: arquivo trocado): também pede a senha.
        a.sair();
        QTRY_COMPARE(a.estado(), QStringLiteral("trancado"));
        {
            QFile f(Social::arquivoDaChave());
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QByteArray(43, 'x'));
        }
        a.conectar();
        QVERIFY(antiga.wait(15000));
        QVERIFY(a.estado() == QStringLiteral("trancado"));
        a.entrarComSenhaAntiga(nova);
        QVERIFY(entrouA.wait(15000));

        QSignalSpy entrouB(&b, &Social::entrou);
        b.conectar();
        QVERIFY(entrouB.wait(15000));
        QTRY_COMPARE(b.estado(), QStringLiteral("online"));

        // Ana pede; Bia recebe o pedido e aceita.
        QSignalSpy pedido(&b, &Social::pedidoRecebido);
        a.adicionar(b.meuId(), QStringLiteral("Bia"), QStringLiteral("oi, é a Ana"));
        QTRY_COMPARE(a.pedidos().size(), 1);
        QVERIFY(portaDireta(sa, b.minhaChave(), b.portaDireta()));
        QVERIFY(pedido.wait(15000));
        QTRY_COMPARE(b.pedidos().size(), 1);
        QCOMPARE(b.pedidos().first().toMap().value(QStringLiteral("estado")).toString(), QStringLiteral("pending_in"));
        QVERIFY(portaDireta(sb, a.minhaChave(), a.portaDireta()));
        b.aceitar(a.minhaChave());
        QTRY_COMPARE_WITH_TIMEOUT(a.amigos().size(), 1, 15000);
        QTRY_VERIFY_WITH_TIMEOUT(a.amigos().first().toMap().value(QStringLiteral("online")).toBool(), 15000);
        QVERIFY(a.pedidos().isEmpty());

        // Mensagem com acento e quebra de linha chega igual e entra no histórico.
        QSignalSpy recebida(&b, &Social::mensagemRecebida);
        a.enviar(b.minhaChave(), QStringLiteral("Olá, Bia!\nVamos jogar? ❤"));
        QVERIFY(recebida.wait(15000));
        QCOMPARE(recebida.last().at(0).toString(), a.minhaChave());
        QCOMPARE(recebida.last().at(2).toString(), QStringLiteral("Olá, Bia!\nVamos jogar? ❤"));
        QTRY_COMPARE(b.naoLidas(), 1);
        QSignalSpy historico(&b, &Social::historicoChegou);
        b.pedirHistorico(a.minhaChave());
        QVERIFY(historico.wait(5000));
        const QVariantList msgs = historico.last().at(1).toList();
        QCOMPARE(msgs.size(), 1);
        QVERIFY(!msgs.first().toMap().value(QStringLiteral("minha")).toBool());
        b.marcarLido(a.minhaChave());
        QTRY_COMPARE(b.naoLidas(), 0);

        // Bia sai: Ana vê a amiga offline.
        b.sair();
        QTRY_VERIFY_WITH_TIMEOUT(!a.amigos().first().toMap().value(QStringLiteral("online")).toBool(), 15000);
    }
};

QTEST_GUILESS_MAIN(TstSocial)
#include "tst_social.moc"
