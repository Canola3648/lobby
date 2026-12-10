// Storage: disk space (Manage data) and how much the standard screenshot, video
// and download folders take.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Storage : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ name, free ("25.6 GB"), used (0..1) }]: system disk and, if there is
    // one, the home folder on another disk or an external disk.
    Q_PROPERTY(QVariantList disks READ disks NOTIFY disksChanged)
    // [{ name, path, size ("1.2 GB") }] of Pictures, Videos and Downloads.
    Q_PROPERTY(QVariantList folders READ folders NOTIFY foldersChanged)

public:
    explicit Storage(QObject *parent);
    static Storage *instance();
    static Storage *create(QQmlEngine *, QJSEngine *);

    QVariantList disks() const { return m_disks; }
    QVariantList folders() const { return m_folders; }

    Q_INVOKABLE void refresh();
    static QString formatSize(qint64 bytes);

signals:
    void disksChanged();
    void foldersChanged();

private:
    QVariantList m_disks;
    QVariantList m_folders;
};
