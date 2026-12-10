// Browser favorites: a list of { title, address } in a JSON file in the
// browser's data folder (~/.local/share/lblaunch/lblaunch-browser), outside the
// QtWebEngine folder: clearing browsing data does not delete the favorites.
#pragma once

#include <QObject>
#include <QVariantList>

class Favorites : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged)

public:
    // empty file: the default (favorites.json in the data folder).
    explicit Favorites(const QString &file = QString(), QObject *parent = nullptr);

    QVariantList list() const { return m_list; }
    Q_INVOKABLE bool has(const QString &address) const;
    // The newest comes first. A repeat only updates the title.
    Q_INVOKABLE void add(const QString &title, const QString &address);
    Q_INVOKABLE void remove(const QString &address);

signals:
    void listChanged();

private:
    void save() const;
    QString m_file;
    QVariantList m_list;
};

// Browsing data: delete everything websites store (cookies, cache, history,
// local storage). While the browser is open Chromium holds these files; so
// clearing sets a flag and the browser reopens itself (same process, through
// exec), deleting the folder before QtWebEngine starts.
class NavigationData : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString dataFolder READ dataFolder CONSTANT)
    Q_PROPERTY(QString cacheFolder READ cacheFolder CONSTANT)
public:
    using QObject::QObject;
    static QString dataFolder();
    static QString cacheFolder();
    // Called in main, before QtWebEngine: deletes if it was requested.
    static void clearIfRequested();
    // Sets the flag, saves the current address and reopens the browser.
    Q_INVOKABLE void clearAndReopen(const QString &currentAddress);
};
