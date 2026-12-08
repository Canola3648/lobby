// Novidades: leitura de feeds (RSS 1.0, RSS 2.0, Atom), canais e "Novo".
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "novidades.h"

class TstNovidades : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toUtf8());
        qputenv("LBLAUNCH_NOVIDADES_SEM_REDE", "1");
    }

    void rss2()
    {
        const QByteArray xml = "<?xml version=\"1.0\"?><rss version=\"2.0\" xmlns:content=\"http://purl.org/rss/1.0/modules/content/\"><channel><title>Canal</title>"
            "            <item><title>Primeira &amp; boa</title><link>https://exemplo.org/1</link>"
            "              <description>&lt;p&gt;Resumo&lt;/p&gt;</description>"
            "              <content:encoded><![CDATA[<p>Texto <b>completo</b>&nbsp;aqui.</p><p>Segundo parágrafo.</p>]]></content:encoded>"
            "              <pubDate>Tue, 08 Dec 2026 14:07:24 +0000</pubDate></item>"
            "            <item><title>Segunda</title><pubDate>Mon, 07 Dec 2026 10:00:00 +0000</pubDate></item>"
            "            </channel></rss>";
        const auto itens = Novidades::lerFeed(xml);
        QCOMPARE(itens.size(), 2);
        QCOMPARE(itens[0].titulo, QStringLiteral("Primeira & boa"));
        QCOMPARE(itens[0].link, QStringLiteral("https://exemplo.org/1"));
        QCOMPARE(itens[0].texto, QStringLiteral("Texto completo aqui.\nSegundo parágrafo."));
        QCOMPARE(itens[0].data, QDateTime(QDate(2026, 12, 8), QTime(14, 7, 24), QTimeZone::UTC));
    }

    void rss1EAtom()
    {
        const QByteArray rdf = "<rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\" xmlns=\"http://purl.org/rss/1.0/\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\">"
            "            <channel><title>Debian</title></channel>"
            "            <item rdf:about=\"x\"><title>Debian 13.3 lançado</title><link>https://debian.org/n</link><dc:date>2026-11-21T00:00:00+00:00</dc:date></item>"
            "            </rdf:RDF>";
        auto itens = Novidades::lerFeed(rdf);
        QCOMPARE(itens.size(), 1);
        QCOMPARE(itens[0].titulo, QStringLiteral("Debian 13.3 lançado"));
        QVERIFY(itens[0].data.isValid());

        const QByteArray atom = "<feed xmlns=\"http://www.w3.org/2005/Atom\"><title>A</title>"
            "            <entry><title>Entrada</title><link rel=\"alternate\" href=\"https://a.org/e\"/><updated>2026-12-01T10:00:00Z</updated>"
            "            <summary>Curto</summary></entry></feed>";
        itens = Novidades::lerFeed(atom);
        QCOMPARE(itens.size(), 1);
        QCOMPARE(itens[0].link, QStringLiteral("https://a.org/e"));
        QCOMPARE(itens[0].texto, QStringLiteral("Curto"));
        QVERIFY(Novidades::lerFeed("lixo <<").isEmpty());
    }

    void canaisESeguir()
    {
        QTemporaryDir pasta;
        QFile f(pasta.path() + QStringLiteral("/canais.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"canais\":["
            "            {\"id\":\"a\",\"nome\":\"Lobby\",\"publicador\":\"Lobby\",\"cor\":\"#58D8A4\",\"seguindo\":true,"
            "             \"itens\":[{\"titulo\":\"Velha\",\"data\":\"2026-01-01\"},{\"titulo\":\"Nova\",\"data\":\"2026-12-01\",\"arte\":\"Arte\"}]},"
            "            {\"id\":\"b\",\"nome\":\"Outro\",\"publicador\":\"X\",\"cor\":\"#123456\",\"seguindo\":false,\"feed\":\"https://exemplo.invalid/feed\"}]}");
        f.close();
        // Feed guardado no cache aparece mesmo sem rede.
        QDir().mkpath(pasta.path() + QStringLiteral("/cache"));
        QFile cache(pasta.path() + QStringLiteral("/cache/b.xml"));
        QVERIFY(cache.open(QIODevice::WriteOnly));
        cache.write("<rss><channel><item><title>Do feed</title><pubDate>Wed, 02 Dec 2026 10:00:00 +0000</pubDate></item></channel></rss>");
        cache.close();

        Novidades n(f.fileName(), pasta.path() + QStringLiteral("/cache"), nullptr);
        QCOMPARE(n.canais().size(), 2);
        QVariantList itens = n.itens();
        QCOMPARE(itens.size(), 2);   // só o canal seguido
        QCOMPARE(itens[0].toMap().value("titulo").toString(), QStringLiteral("Nova"));
        QCOMPARE(itens[0].toMap().value("arte").toString(), QStringLiteral("Arte"));
        QCOMPARE(itens[1].toMap().value("arte").toString(), QStringLiteral("Lobby"));   // sem arte: nome do canal
        QVERIFY(n.temNovidade());

        QSignalSpy mudou(&n, &Novidades::mudou);
        n.seguir(QStringLiteral("b"), true);
        QCOMPARE(mudou.count(), 1);
        itens = n.itens();
        QCOMPARE(itens.size(), 3);
        QCOMPARE(itens[0].toMap().value("titulo").toString(), QStringLiteral("Do feed"));   // 02/12 é mais nova que 01/12
        QVERIFY(n.canais()[1].toMap().value("seguindo").toBool());

        n.marcarVisto();
        QVERIFY(!n.temNovidade());
        QVERIFY(!n.canais()[0].toMap().value("novo").toBool());
        n.seguir(QStringLiteral("b"), false);
    }

private:
    QTemporaryDir m_config;
};

QTEST_GUILESS_MAIN(TstNovidades)
#include "tst_novidades.moc"
