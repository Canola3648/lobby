// Library: installed games and apps, read from the .desktop shortcuts in the
// XDG folders (including the ones created by Steam and Flatpak). They become
// the Home tiles, from the most recent to the oldest. Steam only exists on x64;
// on ARM its shortcuts simply do not show up.
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

struct DesktopInput
{
    QString id;          // file name without .desktop
    QString name;
    QStringList command; // already without the %f, %u... codes
    QString icon;       // file path or theme name
    QStringList categories;
    QString file;     // path of the .desktop
    bool valid = false; // Type=Application, visible, with Exec
};

class Library : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ id, name, icon (url or ""), color }] in order of use.
    Q_PROPERTY(QVariantList games READ games NOTIFY gamesChanged)
    Q_PROPERTY(int historyRevision READ historyRevision NOTIFY historyChanged)

public:
    Library(const QStringList &dataFolders, QObject *parent);
    static Library *instance();
    static Library *create(QQmlEngine *, QJSEngine *);

    QVariantList games() const { return m_games; }
    Q_INVOKABLE void refresh();
    // Command to open it (empty if the id does not exist).
    QStringList command(const QString &id) const;
    QString name(const QString &id) const;
    // Marks the use (the game moves to the first tile).
    Q_INVOKABLE void markUsed(const QString &id);

    // Play history: time played per game, from the last used to the first. [{
    // id, name, icon, color, seconds }]. The argument only makes QML re-evaluate
    // when the history revision changes.
    Q_INVOKABLE QVariantList history(int revision = 0) const;
    Q_INVOKABLE void deleteHistory();
    void registerTime(const QString &id, qint64 seconds);
    int historyRevision() const { return m_historyRevision; }

    // Software options: package, version, origin, data folder... Slow (dpkg,
    // apt-cache): runs in another thread and arrives through the details-ready
    // signal.
    Q_INVOKABLE void loadDetails(const QString &id);
    // Removes the package (pkexec apt-get remove: asks for the password through
    // the shell card). Saved data stays in the home folder.
    Q_INVOKABLE void uninstall(const QString &id, const QString &package);
    // Open this game through gamescope (only if it is installed).
    Q_INVOKABLE bool gamescopeInstalled() const;
    Q_INVOKABLE bool usesGamescope(const QString &id) const;
    Q_INVOKABLE void setGamescope(const QString &id, bool use);

    // For the tests and for details(): where the game usually keeps its data.
    static QString dataFolder(const QString &id, const QStringList &command, const QString &home);
    // "Installed" and "Candidate" versions from the apt-cache policy output.
    static QPair<QString, QString> readPolicy(const QString &output);

    static DesktopInput readDesktop(const QByteArray &content, const QString &id);
    static QStringList clearCommand(const QString &exec);
    static bool isGame(const DesktopInput &e);
    // XDG data folders (XDG_DATA_HOME + XDG_DATA_DIRS + Flatpak).
    static QStringList defaultFolders();

signals:
    void gamesChanged();
    void historyChanged();
    void detailsReady(const QString &id, const QVariantMap &details);
    void uninstallDone(const QString &id, bool ok, const QString &message);

private:
    QString findIcon(const QString &name) const;
    QString iconColor(const QString &file);

    QStringList m_folders;
    QVariantList m_games;
    QHash<QString, DesktopInput> m_inputs;
    QHash<QString, QString> m_colors;
    QFileSystemWatcher m_watcher;
    int m_historyRevision = 0;
};
