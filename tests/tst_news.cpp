// Novidades: leitura de feeds (RSS 1.0, RSS 2.0, Atom), canais e "Novo".
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "news.h"

class TstNews : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toUtf8());
        qputenv("LBLAUNCH_NEWS_OFFLINE", "1");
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
        const auto items = News::readFeed(xml);
        QCOMPARE(items.size(), 2);
        QCOMPARE(items[0].title, QStringLiteral("Primeira & boa"));
        QCOMPARE(items[0].link, QStringLiteral("https://exemplo.org/1"));
        QCOMPARE(items[0].caption, QStringLiteral("Texto completo aqui.\nSegundo parágrafo."));
        QCOMPARE(items[0].data, QDateTime(QDate(2026, 12, 8), QTime(14, 7, 24), QTimeZone::UTC));
    }

    void rss1AndAtom()
    {
        const QByteArray rdf = "<rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\" xmlns=\"http://purl.org/rss/1.0/\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\">"
            "            <channel><title>Debian</title></channel>"
            "            <item rdf:about=\"x\"><title>Debian 13.3 lançado</title><link>https://debian.org/n</link><dc:date>2026-11-21T00:00:00+00:00</dc:date></item>"
            "            </rdf:RDF>";
        auto items = News::readFeed(rdf);
        QCOMPARE(items.size(), 1);
        QCOMPARE(items[0].title, QStringLiteral("Debian 13.3 lançado"));
        QVERIFY(items[0].data.isValid());

        const QByteArray atom = "<feed xmlns=\"http://www.w3.org/2005/Atom\"><title>A</title>"
            "            <entry><title>Entrada</title><link rel=\"alternate\" href=\"https://a.org/e\"/><updated>2026-12-01T10:00:00Z</updated>"
            "            <summary>Curto</summary></entry></feed>";
        items = News::readFeed(atom);
        QCOMPARE(items.size(), 1);
        QCOMPARE(items[0].link, QStringLiteral("https://a.org/e"));
        QCOMPARE(items[0].caption, QStringLiteral("Curto"));
        QVERIFY(News::readFeed("lixo <<").isEmpty());
    }

    void channelsAndFollow()
    {
        QTemporaryDir folder;
        QFile f(folder.path() + QStringLiteral("/channels.json"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("{\"channels\":["
            "            {\"id\":\"a\",\"name\":\"Lobby\",\"publisher\":\"Lobby\",\"color\":\"#58D8A4\",\"following\":true,"
            "             \"items\":[{\"title\":\"Velha\",\"date\":\"2026-01-01\"},{\"title\":\"Nova\",\"date\":\"2026-12-01\",\"art\":\"Arte\"}]},"
            "            {\"id\":\"b\",\"name\":\"Outro\",\"publisher\":\"X\",\"color\":\"#123456\",\"following\":false,\"feed\":\"https://exemplo.invalid/feed\"}]}");
        f.close();
        // Feed guardado no cache aparece mesmo sem rede.
        QDir().mkpath(folder.path() + QStringLiteral("/cache"));
        QFile cache(folder.path() + QStringLiteral("/cache/b.xml"));
        QVERIFY(cache.open(QIODevice::WriteOnly));
        cache.write("<rss><channel><item><title>Do feed</title><pubDate>Wed, 02 Dec 2026 10:00:00 +0000</pubDate></item></channel></rss>");
        cache.close();

        News n(f.fileName(), folder.path() + QStringLiteral("/cache"), nullptr);
        QCOMPARE(n.channels().size(), 2);
        QVariantList items = n.items();
        QCOMPARE(items.size(), 2);   // só o canal seguido
        QCOMPARE(items[0].toMap().value("title").toString(), QStringLiteral("Nova"));
        QCOMPARE(items[0].toMap().value("artwork").toString(), QStringLiteral("Arte"));
        QCOMPARE(items[1].toMap().value("artwork").toString(), QStringLiteral("Lobby"));   // sem arte: nome do canal
        QVERIFY(n.hasNews());

        QSignalSpy changed(&n, &News::changed);
        n.follow(QStringLiteral("b"), true);
        QCOMPARE(changed.count(), 1);
        items = n.items();
        QCOMPARE(items.size(), 3);
        QCOMPARE(items[0].toMap().value("title").toString(), QStringLiteral("Do feed"));   // 02/12 é mais nova que 01/12
        QVERIFY(n.channels()[1].toMap().value("following").toBool());

        n.markSeen();
        QVERIFY(!n.hasNews());
        QVERIFY(!n.channels()[0].toMap().value("newOne").toBool());
        n.follow(QStringLiteral("b"), false);
    }

private:
    QTemporaryDir m_config;
};

QTEST_GUILESS_MAIN(TstNews)
#include "tst_news.moc"
