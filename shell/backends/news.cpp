#include "i18n.h"
#include "news.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTextDocumentFragment>
#include <QXmlStreamReader>
#include <algorithm>

namespace {
constexpr qint64 feedIntervalS = 3600;
constexpr int maxByChannel = 30;

QDateTime readDate(const QString &caption)
{
    const QString t = caption.trimmed();
    QDateTime d = QDateTime::fromString(t, Qt::RFC2822Date);
    if (!d.isValid())
        d = QDateTime::fromString(t, Qt::ISODate);
    if (!d.isValid())
        d = QDateTime::fromString(t, Qt::ISODateWithMs);
    if (!d.isValid())
        d = QDateTime(QDate::fromString(t.left(10), Qt::ISODate), QTime(12, 0));
    return d;
}
} // namespace

News::News(const QString &channelsFile, const QString &cacheFolder, QObject *parent)
    : QObject(parent)
    , m_cacheFolder(cacheFolder)
    , m_config(new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch"), this))
{
    // Texts of the built-in channels are in English and go through the
    // interface translation (assets/i18n).
    const auto localized = [](const QJsonValue &v) {
        return QCoreApplication::translate("Lobby", v.toString().toUtf8().constData());
    };
    QFile f(channelsFile);
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonArray list = QJsonDocument::fromJson(f.readAll()).object().value(QStringLiteral("channels")).toArray();
    for (const QJsonValue &v : list) {
        const QJsonObject o = v.toObject();
        Channel c;
        c.id = o.value(QStringLiteral("id")).toString();
        c.name = localized(o.value(QStringLiteral("name")));
        c.publisher = localized(o.value(QStringLiteral("publisher")));
        c.initial = o.value(QStringLiteral("initial")).toString(c.name.left(1).toUpper());
        c.colorValue = o.value(QStringLiteral("color")).toString();
        c.tint = o.value(QStringLiteral("tint")).toString(QStringLiteral("#FFFFFF"));
        c.feed = o.value(QStringLiteral("feed")).toString();
        c.followingDefault = o.value(QStringLiteral("following")).toBool();
        for (const QJsonValue &iv : o.value(QStringLiteral("items")).toArray()) {
            const QJsonObject io = iv.toObject();
            c.items << Item{ localized(io.value(QStringLiteral("title"))), localized(io.value(QStringLiteral("text"))),
                             io.value(QStringLiteral("link")).toString(), localized(io.value(QStringLiteral("art"))),
                             io.value(QStringLiteral("color")).toString(), readDate(io.value(QStringLiteral("date")).toString()) };
        }
        // Feed saved last time.
        if (!c.feed.isEmpty()) {
            QFile cache(cacheFile(c.id));
            if (cache.open(QIODevice::ReadOnly)) {
                c.items = readFeed(cache.readAll());
                c.downloadedAt = QFileInfo(cache).lastModified();
            }
        }
        if (!c.id.isEmpty())
            m_channels << c;
    }
}

News *News::instance()
{
    static News *single = new News(QStringLiteral(":/lblaunch/news/channels.json"),
                                            QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                                                + QStringLiteral("/lblaunch/news"),
                                            nullptr);
    return single;
}

News *News::create(QQmlEngine *, QJSEngine *)
{
    auto *n = instance();
    QJSEngine::setObjectOwnership(n, QJSEngine::CppOwnership);
    return n;
}

QString News::cacheFile(const QString &id) const
{
    return m_cacheFolder + QLatin1Char('/') + id + QStringLiteral(".xml");
}

bool News::following(const Channel &c) const
{
    return m_config->value(QStringLiteral("news/following/") + c.id, c.followingDefault).toBool();
}

QDateTime News::lastDate(const Channel &c) const
{
    QDateTime d;
    for (const Item &i : c.items)
        if (!d.isValid() || i.date > d)
            d = i.date;
    return d;
}

QVariantList News::channels() const
{
    const QDateTime seen = m_config->value(QStringLiteral("news/seenAt")).toDateTime();
    QVariantList list;
    for (const Channel &c : m_channels) {
        const QDateTime last = lastDate(c);
        list << QVariantMap{
            { QStringLiteral("id"), c.id },
            { QStringLiteral("name"), c.name },
            { QStringLiteral("publisher"), c.publisher },
            { QStringLiteral("colorValue"), c.colorValue },
            { QStringLiteral("tint"), c.tint },
            { QStringLiteral("initial"), c.initial },
            { QStringLiteral("following"), following(c) },
            { QStringLiteral("newOne"), last.isValid() && (!seen.isValid() || last > seen) },
            { QStringLiteral("hasFeed"), !c.feed.isEmpty() },
        };
    }
    return list;
}

bool News::hasNews() const
{
    const QDateTime seen = m_config->value(QStringLiteral("news/seenAt")).toDateTime();
    for (const Channel &c : m_channels) {
        const QDateTime last = lastDate(c);
        if (following(c) && last.isValid() && (!seen.isValid() || last > seen))
            return true;
    }
    return false;
}

QVariantList News::items() const
{
    struct Pair { const Channel *channel; const Item *item; };
    QList<Pair> all;
    for (const Channel &c : m_channels)
        if (following(c))
            for (const Item &i : c.items)
                all << Pair{ &c, &i };
    std::stable_sort(all.begin(), all.end(), [](const Pair &a, const Pair &b) { return a.item->date > b.item->date; });
    QVariantList list;
    for (const Pair &p : std::as_const(all)) {
        const Channel &c = *p.channel;
        const Item &i = *p.item;
        list << QVariantMap{
            { QStringLiteral("channel"), c.id },
            { QStringLiteral("channelName"), c.name },
            { QStringLiteral("channelColor"), c.colorValue },
            { QStringLiteral("channelTint"), c.tint },
            { QStringLiteral("initial"), c.initial },
            { QStringLiteral("title"), i.title },
            { QStringLiteral("caption"), i.caption },
            { QStringLiteral("link"), i.link },
            { QStringLiteral("artwork"), i.artwork.isEmpty() ? c.name : i.artwork },
            { QStringLiteral("colorValue"), i.colorValue.isEmpty() ? c.colorValue : i.colorValue },
            { QStringLiteral("date"), i.date },
            { QStringLiteral("dateText"), i.date.isValid() ? uiLocale().toString(i.date.toLocalTime().date(), QLocale::ShortFormat) : QString() },
        };
    }
    return list;
}

void News::refresh(bool force)
{
    if (qEnvironmentVariableIsSet("LBLAUNCH_NEWS_OFFLINE"))
        return;
    const QDateTime now = QDateTime::currentDateTime();
    for (Channel &c : m_channels) {
        if (c.feed.isEmpty() || !following(c))
            continue;
        if (!force && c.downloadedAt.isValid() && c.downloadedAt.secsTo(now) < feedIntervalS)
            continue;
        download(c);
    }
}

void News::download(Channel &c)
{
    if (!m_network) {
        m_network = new QNetworkAccessManager(this);
        m_network->setTransferTimeout(15000);
    }
    QNetworkRequest currentRequest{ QUrl(c.feed) };
    currentRequest.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Lobby"));
    currentRequest.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *response = m_network->get(currentRequest);
    ++m_pending;
    emit loadingChanged();
    const QString id = c.id;
    connect(response, &QNetworkReply::finished, this, [this, response, id] {
        response->deleteLater();
        --m_pending;
        emit loadingChanged();
        if (response->error() != QNetworkReply::NoError)
            return;
        const QByteArray xml = response->readAll();
        const QList<Item> read = readFeed(xml);
        if (read.isEmpty())
            return;
        for (Channel &c : m_channels) {
            if (c.id != id)
                continue;
            c.items = read;
            c.downloadedAt = QDateTime::currentDateTime();
        }
        QDir().mkpath(m_cacheFolder);
        QFile cache(cacheFile(id));
        if (cache.open(QIODevice::WriteOnly))
            cache.write(xml);
        emit changed();
    });
}

void News::follow(const QString &id, bool value)
{
    m_config->setValue(QStringLiteral("news/following/") + id, value);
    emit changed();
    if (value)
        refresh();
}

void News::markSeen()
{
    m_config->setValue(QStringLiteral("news/seenAt"), QDateTime::currentDateTime());
    emit changed();
}

QString News::cleanText(const QString &html)
{
    QString t = html;
    // Paragraphs and line breaks become lines before the tags are stripped.
    t.replace(QRegularExpression(QStringLiteral("<\\s*(br|/p|/li|/h\\d)\\s*/?>"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("\n"));
    t = QTextDocumentFragment::fromHtml(t).toPlainText();
    t.replace(QChar::Nbsp, QLatin1Char(' '));
    t.replace(QRegularExpression(QStringLiteral("[ \\t]+")), QStringLiteral(" "));
    t.replace(QRegularExpression(QStringLiteral(" *\\n *")), QStringLiteral("\n"));
    t.replace(QRegularExpression(QStringLiteral("\\n{3,}")), QStringLiteral("\n\n"));
    return t.trimmed();
}

QList<News::Item> News::readFeed(const QByteArray &xml)
{
    QList<Item> items;
    QXmlStreamReader r(xml);
    Item current;
    bool inside = false;
    while (!r.atEnd()) {
        r.readNext();
        const QStringView name = r.name();
        if (r.isStartElement()) {
            if (name == u"item" || name == u"entry") {
                current = Item();
                inside = true;
                continue;
            }
            if (!inside)
                continue;
            if (name == u"title") {
                current.title = cleanText(r.readElementText(QXmlStreamReader::IncludeChildElements));
            } else if (name == u"link") {
                const QString href = r.attributes().value(QStringLiteral("href")).toString();
                const QString rel = r.attributes().value(QStringLiteral("rel")).toString();
                const QString caption = r.readElementText().trimmed();
                if (current.link.isEmpty() || rel == u"alternate")
                    current.link = href.isEmpty() ? caption : href;
            } else if (name == u"description" || name == u"summary" || name == u"content" || name == u"encoded") {
                const QString caption = cleanText(r.readElementText(QXmlStreamReader::IncludeChildElements));
                // Keep the most complete one (content:encoded usually has the full
                // text).
                if (caption.size() > current.caption.size())
                    current.caption = caption;
            } else if (name == u"pubDate" || name == u"date" || name == u"updated" || name == u"published") {
                const QDateTime d = readDate(r.readElementText());
                if (d.isValid() && (!current.date.isValid() || name != u"updated"))
                    current.date = d;
            }
        } else if (r.isEndElement() && (name == u"item" || name == u"entry")) {
            inside = false;
            if (!current.title.isEmpty())
                items << current;
            if (items.size() >= maxByChannel)
                break;
        }
    }
    return items;
}
