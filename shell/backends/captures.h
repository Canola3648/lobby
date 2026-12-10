// Screenshots: a picture of the whole shell window, already composited (Home,
// menus and the open game, which is a client of the shell compositor). Saved as
// PNG in the user's Pictures folder (XDG), with no folder of its own.
#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Captures : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)

public:
    explicit Captures(QObject *parent);
    static Captures *instance();
    static Captures *create(QQmlEngine *, QJSEngine *);

    bool saving() const { return m_saving; }
    // Takes the picture now; the file is written in another thread and arrives
    // in saved(). "source" goes into the name (e.g. the game id); empty =
    // "Lobby".
    Q_INVOKABLE bool capture(QQuickWindow *win, const QString &origin = QString());

    // Folder and file name (for the tests).
    static QString folder();
    static QString buildFileName(const QString &origin, const QDateTime &when);
    // For the tests: another folder instead of Pictures.
    void setFolder(const QString &folder) { m_folder = folder; }

signals:
    void saved(const QString &file);
    void failed(const QString &message);
    void savingChanged();

private:
    bool m_saving = false;
    QString m_folder;
};
