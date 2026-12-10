// The browser's ad blocker, on by default. Uses the public EasyList (ads),
// EasyList Portuguese and EasyPrivacy (trackers) lists, downloaded to
// ~/.cache and refreshed every 4 days.
// Understands the essentials of the Adblock Plus format:
//   ||domain^            blocks the domain (and subdomains)
//   ||domain^$third-party only when it comes from another site
//   @@||domain^          exception (never blocks)
//   ##selector           hides the element on every site
//   site.com##selector   hides it only on that site
// The rest (path rules, per-type options, extended syntax) is left out: it
// catches most ads without risking breaking pages.
#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QWebEngineUrlRequestInterceptor>
#include <memory>

class QNetworkAccessManager;

class Blocker : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT
    Q_PROPERTY(bool isActive READ isActive WRITE setActive NOTIFY isActiveChanged)
    Q_PROPERTY(int rules READ rules NOTIFY rulesChanged)
    // CSS that hides ads on every site (## rules).
    Q_PROPERTY(QString generalCss READ generalCss NOTIFY rulesChanged)
    // Blocked since the current page started loading.
    Q_PROPERTY(int blockedInPage READ blockedInPage NOTIFY blockedInPageChanged)

public:
    explicit Blocker(QObject *parent = nullptr);
    ~Blocker() override;

    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

    bool isActive() const { return m_isActive; }
    void setActive(bool a);
    int rules() const;
    QString generalCss() const;
    int blockedInPage() const { return m_onPage; }

    // CSS for that site only (site.com##selector rules), added to the general
    // one.
    Q_INVOKABLE QString siteCss(const QString &host) const;
    Q_INVOKABLE void newPage();

    // The compiled rules (the parser is public for the tests).
    struct Rules {
        QSet<QString> lock, third_party, exceptions;
        QStringList generalSelectors;
        QHash<QString, QStringList> selectorsPerSite;
        QString css;
    };
    static void readList(const QString &caption, Rules &r);
    static bool block(const Rules &r, const QString &host, const QString &pageHost);

signals:
    void isActiveChanged();
    void rulesChanged();
    void blockedInPageChanged();

private:
    void load();
    void downloadIfExpired();
    QString folder() const;

    bool m_isActive = true;
    int m_onPage = 0;
    std::shared_ptr<const Rules> m_rules;
    QNetworkAccessManager *m_network = nullptr;
    int m_downloading = 0;
    bool m_checked = false;
    bool m_downloadedAny = false;
};
