#include "blocker.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QWebEngineUrlRequestInfo>

namespace {
struct List {
    const char *file;
    const char *address;
};
constexpr List lists[] = {
    { "easylist.txt", "https://easylist.to/easylist/easylist.txt" },
    { "easylistportuguese.txt", "https://easylist-downloads.adblockplus.org/easylistportuguese.txt" },
    { "easyprivacy.txt", "https://easylist.to/easylist/easyprivacy.txt" },
};
constexpr qint64 validityMs = 4LL * 24 * 3600 * 1000; // the lists ask for 4 days
// Until the lists arrive (first run without network): the biggest ones.
constexpr const char *basicDomains[] = {
    "doubleclick.net", "googlesyndication.com", "googleadservices.com", "adservice.google.com",
    "googletagservices.com", "pagead2.googlesyndication.com", "adnxs.com", "criteo.com", "criteo.net",
    "taboola.com", "outbrain.com", "amazon-adsystem.com", "adsrvr.org", "pubmatic.com", "rubiconproject.com",
    "openx.net", "casalemedia.com", "moatads.com", "scorecardresearch.com", "smartadserver.com",
    "teads.tv", "yieldmo.com", "media.net", "popads.net", "propellerads.com", "adform.net",
};

QSettings setting()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch-browser"));
}

// "example.com.br" for "a.b.example.com.br": enough to tell whether a request
// comes from the same site (without the full public suffix list).
QString siteOf(const QString &host)
{
    const QStringList parts = host.split(u'.', Qt::SkipEmptyParts);
    if (parts.size() <= 2)
        return host;
    // Short second level (com.br, co.uk, gov.br...): takes three parts.
    const bool shortForm = parts.at(parts.size() - 2).size() <= 3 && parts.last().size() == 2;
    return parts.mid(parts.size() - (shortForm ? 3 : 2)).join(u'.');
}

bool containsSuffix(const QSet<QString> &set, const QString &host)
{
    if (set.isEmpty())
        return false;
    QStringView h(host);
    for (;;) {
        if (set.contains(h.toString()))
            return true;
        const qsizetype point = h.indexOf(u'.');
        if (point < 0)
            return false;
        h = h.mid(point + 1);
    }
}

// Domain of a "||domain^" rule (or "||domain^$options"); empty if the rule has a path.
QString ruleDomain(QStringView body, QStringView &options)
{
    const qsizetype dollar = body.indexOf(u'$');
    options = dollar >= 0 ? body.mid(dollar + 1) : QStringView();
    QStringView targetItem = dollar >= 0 ? body.left(dollar) : body;
    if (!targetItem.endsWith(u'^'))
        return {};
    targetItem.chop(1);
    for (QChar c : targetItem)
        if (!(c.isLetterOrNumber() || c == u'.' || c == u'-'))
            return {};
    return targetItem.toString().toLower();
}
} // namespace

Blocker::Blocker(QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent)
{
    m_isActive = setting().value(QStringLiteral("browser/blockAds"), true).toBool();
    auto basic = std::make_shared<Rules>();
    for (const char *d : basicDomains)
        basic->lock.insert(QString::fromLatin1(d));
    m_rules = basic;
    // After the window opens: reading and compiling the lists does not delay the
    // start page.
    QTimer::singleShot(0, this, &Blocker::load);
}

Blocker::~Blocker() = default;

QString Blocker::folder() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/lblaunch/browser/lists");
}

void Blocker::setActive(bool a)
{
    if (m_isActive == a)
        return;
    m_isActive = a;
    setting().setValue(QStringLiteral("browser/blockAds"), a);
    emit isActiveChanged();
}

int Blocker::rules() const
{
    return int(m_rules->lock.size() + m_rules->third_party.size() + m_rules->generalSelectors.size());
}

QString Blocker::generalCss() const
{
    return m_rules->css;
}

QString Blocker::siteCss(const QString &host) const
{
    QString css;
    QStringView h(host);
    for (;;) {
        for (const QString &s : m_rules->selectorsPerSite.value(h.toString()))
            css += s + QStringLiteral("{display:none!important}\n");
        const qsizetype point = h.indexOf(u'.');
        if (point < 0)
            break;
        h = h.mid(point + 1);
    }
    return css;
}

void Blocker::newPage()
{
    if (m_onPage == 0)
        return;
    m_onPage = 0;
    emit blockedInPageChanged();
}

void Blocker::readList(const QString &caption, Rules &r)
{
    for (QStringView row : QStringView(caption).split(u'\n')) {
        row = row.trimmed();
        if (row.isEmpty() || row.startsWith(u'!') || row.startsWith(u'['))
            continue;
        QStringView options;
        if (row.startsWith(u"@@||")) {
            const QString d = ruleDomain(row.mid(4), options);
            if (!d.isEmpty())
                r.exceptions.insert(d);
            continue;
        }
        if (row.startsWith(u"||")) {
            const QString d = ruleDomain(row.mid(2), options);
            if (d.isEmpty())
                continue;
            if (options.isEmpty())
                r.lock.insert(d);
            else if (options == u"third-party" || options == u"3p")
                r.third_party.insert(d);
            continue;
        }
        // Hiding elements: "##selector" or "a.com,b.com##selector" (no "#@#"
        // exceptions, no extended "#?#"/"#$#" syntax and no "~site").
        const qsizetype mark = row.indexOf(u"##");
        if (mark < 0)
            continue;
        const QStringView sites = row.left(mark);
        const QString selector = row.mid(mark + 2).toString();
        if (selector.isEmpty() || selector.contains(QStringLiteral(":-abp-")) || selector.contains(u'{')
            || sites.contains(u'#') || sites.contains(u'~'))
            continue;
        if (sites.isEmpty()) {
            r.generalSelectors.append(selector);
        } else {
            for (QStringView s : sites.split(u','))
                if (!s.isEmpty())
                    r.selectorsPerSite[s.toString().toLower()].append(selector);
        }
    }
}

bool Blocker::block(const Rules &r, const QString &host, const QString &pageHost)
{
    if (host.isEmpty() || containsSuffix(r.exceptions, host))
        return false;
    if (containsSuffix(r.lock, host))
        return true;
    return !pageHost.isEmpty() && siteOf(host) != siteOf(pageHost) && containsSuffix(r.third_party, host);
}

void Blocker::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (!m_isActive)
        return;
    // The page the person opened is never blocked, only what comes inside it.
    if (info.resourceType() == QWebEngineUrlRequestInfo::ResourceTypeMainFrame)
        return;
    const QUrl url = info.requestUrl();
    if (url.scheme() != QLatin1String("http") && url.scheme() != QLatin1String("https")
        && url.scheme() != QLatin1String("ws") && url.scheme() != QLatin1String("wss"))
        return;
    if (block(*m_rules, url.host().toLower(), info.firstPartyUrl().host().toLower())) {
        info.block(true);
        ++m_onPage;
        emit blockedInPageChanged();
    }
}

void Blocker::load()
{
    // Reads and compiles in a separate thread; swaps the rules at once at the
    // end.
    QStringList files;
    for (const List &l : lists)
        files << folder() + u'/' + QString::fromLatin1(l.file);
    auto *work = QThread::create([this, files] {
        auto r = std::make_shared<Rules>();
        for (const char *d : basicDomains)
            r->lock.insert(QString::fromLatin1(d));
        for (const QString &path : files) {
            QFile f(path);
            if (f.open(QIODevice::ReadOnly))
                readList(QString::fromUtf8(f.readAll()), *r);
        }
        // One CSS rule per selector: an invalid selector does not break the
        // others.
        QString css;
        css.reserve(r->generalSelectors.size() * 48);
        for (const QString &s : std::as_const(r->generalSelectors))
            css += s + QStringLiteral("{display:none!important}\n");
        r->css = css;
        std::shared_ptr<const Rules> ready = r;
        QMetaObject::invokeMethod(this, [this, ready] {
            m_rules = ready;
            emit rulesChanged();
        }, Qt::QueuedConnection);
    });
    connect(work, &QThread::finished, work, &QObject::deleteLater);
    // On the first read, checks whether the lists expired (afterwards, every 6
    // h).
    if (!m_checked) {
        m_checked = true;
        connect(work, &QThread::finished, this, &Blocker::downloadIfExpired);
        auto *periodic = new QTimer(this);
        connect(periodic, &QTimer::timeout, this, &Blocker::downloadIfExpired);
        periodic->start(6 * 3600 * 1000);
    }
    work->start(QThread::LowPriority);
}

void Blocker::downloadIfExpired()
{
    if (m_downloading > 0)
        return;
    QDir().mkpath(folder());
    m_downloadedAny = false;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    for (const List &l : lists) {
        const QString path = folder() + u'/' + QString::fromLatin1(l.file);
        const QFileInfo info(path);
        if (info.exists() && now - info.lastModified().toMSecsSinceEpoch() < validityMs)
            continue;
        if (!m_network)
            m_network = new QNetworkAccessManager(this);
        QNetworkRequest currentRequest{ QUrl(QString::fromLatin1(l.address)) };
        currentRequest.setTransferTimeout(60000);
        QNetworkReply *response = m_network->get(currentRequest);
        ++m_downloading;
        connect(response, &QNetworkReply::finished, this, [this, response, path] {
            response->deleteLater();
            const QByteArray savedData = response->readAll();
            // Only replaces the file if a real list came in.
            if (response->error() == QNetworkReply::NoError && savedData.startsWith("[Adblock")) {
                QSaveFile f(path);
                if (f.open(QIODevice::WriteOnly)) {
                    f.write(savedData);
                    if (f.commit())
                        m_downloadedAny = true;
                }
            }
            if (--m_downloading == 0 && (m_downloadedAny || response->error() == QNetworkReply::NoError))
                load(); // recompiles with the new lists
        });
    }
}
