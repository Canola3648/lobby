// Gallery: screenshots and videos from the XDG Pictures and Videos folders,
// from newest to oldest. The game name comes from the file name ("<game
// id>_<date>.png", as the screenshot is saved); other images in the folder show
// as "Lobby".
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Gallery : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ caminho, url, nome, origem, data, video, tamanho }]
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)

public:
    Gallery(const QStringList &folders, QObject *parent);
    static Gallery *instance();
    static Gallery *create(QQmlEngine *, QJSEngine *);

    QVariantList items() const { return m_items; }
    Q_INVOKABLE void refresh();
    // Moves to the trash (it can be restored from the file manager).
    Q_INVOKABLE bool deleteItem(const QStringList &paths);
    // Width × height and size, for "Details".
    Q_INVOKABLE QVariantMap details(const QString &path) const;

    static bool isImage(const QString &file);
    Q_INVOKABLE static bool isVideo(const QString &file);
    // "supertux2_2026-12-08_15-46-28-707.png" → "supertux2"; "" if it is not from
    // Lobby.
    static QString fileOrigin(const QString &file);

signals:
    void itemsChanged();

private:
    QStringList m_folders;
    QVariantList m_items;
    QFileSystemWatcher m_watcher;
    QTimer m_delay;
};
