// News: news channels. The Lobby channel ships with the system
// (assets/news/channels.json); the others are RSS/Atom feeds, downloaded in the
// background at most once an hour and kept in the cache folder (XDG). Without
// internet, what was already kept is shown.
#pragma once

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QNetworkAccessManager;
class QSettings;

class News : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ id, name, publisher, color, tint, initial, following, newOne, hasFeed
    // }]
    Q_PROPERTY(QVariantList channels READ channels NOTIFY changed)
    // News from the followed channels, newest first: [{ channel, channelName, channelColor,
    // channelTint, initial, title, text, link, art, color, date, dateText }]
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    // Some followed channel has news that has not been seen yet.
    Q_PROPERTY(bool hasNews READ hasNews NOTIFY changed)

public:
    struct Item {
        QString title, caption, link, artwork, colorValue;
        QDateTime date;
    };
    struct Channel {
        QString id, name, publisher, initial, colorValue, tint, feed;
        bool followingDefault = false;
        QList<Item> items;
        QDateTime downloadedAt;
    };

    News(const QString &channelsFile, const QString &cacheFolder, QObject *parent);
    static News *instance();
    static News *create(QQmlEngine *, QJSEngine *);

    QVariantList channels() const;
    QVariantList items() const;
    bool loading() const { return m_pending > 0; }
    bool hasNews() const;

    // Downloads the feeds of the followed channels (force = ignores the 1-hour
    // limit).
    Q_INVOKABLE void refresh(bool force = false);
    Q_INVOKABLE void follow(const QString &id, bool follow);
    // The News screen was opened: what exists now is no longer "New".
    Q_INVOKABLE void markSeen();

    // Reads an RSS 1.0, RSS 2.0 or Atom feed.
    static QList<Item> readFeed(const QByteArray &xml);
    // Strips HTML and extra spaces from a feed text.
    static QString cleanText(const QString &html);

signals:
    void changed();
    void loadingChanged();

private:
    bool following(const Channel &c) const;
    QDateTime lastDate(const Channel &c) const;
    void download(Channel &c);
    QString cacheFile(const QString &id) const;

    QList<Channel> m_channels;
    QString m_cacheFolder;
    QNetworkAccessManager *m_network = nullptr;
    int m_pending = 0;
    QSettings *m_config;
};
