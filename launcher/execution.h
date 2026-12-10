// Execution: the open game or app (one at a time, as on a console). Opens the
// process as a Wayland client of the shell compositor and, for games that only
// speak X11, its own full-screen Xwayland. Closing ends the whole process group
// (SIGTERM and, if it does not exit, SIGKILL).
#pragma once

#include <QObject>
#include <QProcess>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Execution : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString activeId READ activeId NOTIFY currentStateChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY currentStateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY currentStateChanged)
    // Suspended (SIGSTOP on the group) while the shell is in front: the game
    // stops and does not read the controller in the background (many read the
    // controller directly, like SDL with background events and the browser).
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    // The shell compositor socket (QML reports it when it creates the
    // compositor).
    Q_PROPERTY(QString socketWayland READ socketWayland WRITE setSocketWayland NOTIFY socketWaylandChanged)
    // false in tests and without a graphical platform (offscreen): no
    // compositor.
    Q_PROPERTY(bool compositorAvailable READ compositorAvailable CONSTANT)

public:
    explicit Execution(QObject *parent);
    ~Execution() override;
    static Execution *instance();
    static Execution *create(QQmlEngine *, QJSEngine *);

    QString activeId() const { return m_id; }
    QString activeName() const { return m_name; }
    bool isRunning() const { return !m_id.isEmpty(); }
    bool suspended() const { return m_suspended; }
    void setSuspended(bool s);
    QString socketWayland() const { return m_socket; }
    void setSocketWayland(const QString &s);
    bool compositorAvailable() const;

    // Opens the Library game. false if one is already open or it does not
    // exist.
    Q_INVOKABLE bool launch(const QString &id);
    Q_INVOKABLE void close();
    // Browser (lblaunch-browser): opens like a game, replacing whatever is open.
    static constexpr const char *browserId = "lblaunch-browser";
    Q_INVOKABLE bool startBrowser(const QString &address = QString());
    // Path of lblaunch-browser (next to the shell, in the build tree or in PATH); "" if there is
    // none.
    Q_INVOKABLE QString browserProgram() const;
    // For the tests: opens any command.
    bool startCommand(const QString &id, const QString &name, const QStringList &command);

    // Does the pid belong to the game (the process itself, one of its children
    // or the Xwayland)?
    Q_INVOKABLE bool gamePid(qint64 pid) const;
    // Is the pid the game's Xwayland? (its window only shows if the game has no
    // Wayland window of its own)
    Q_INVOKABLE bool isXwayland(qint64 pid) const { return pid > 0 && m_xwayland && m_xwayland->processId() == pid; }

    // Game environment: Wayland first, X11 as a fallback.
    static QProcessEnvironment environment(const QProcessEnvironment &base, const QString &socket, const QString &display);

signals:
    void currentStateChanged();
    void suspendedChanged();
    void socketWaylandChanged();
    void ended(const QString &id, int code);
    void failed(const QString &message);

private:
    void processFinished(int code);
    // "On demand" X11 display: the shell reserves the number and opens the
    // sockets; Xwayland only starts when an X11 client connects (Wayland games
    // never pay for it). Returns the number or -1.
    int prepareXDisplay();
    void startXwayland();
    void openProcess(int display);
    void endXwayland();
    void clearAll();

    QString m_id, m_name, m_socket;
    QStringList m_command;
    QPointer<QProcess> m_process;
    QPointer<QProcess> m_xwayland;
    QList<class QSocketNotifier *> m_xWarnings;
    QList<int> m_fdsX;        // listening sockets (abstract and in /tmp/.X11-unix)
    int m_displayX = -1;
    qint64 m_pgid = 0;
    qint64 m_startPage = 0; // ms since the epoch, for the play history
    bool m_suspended = false;
    qint64 m_suspendedSince = 0, m_suspendedTime = 0; // outside play time
    void signalGroup(int sig) const;

public:
    // For the tests.
    int displayX() const { return m_displayX; }
    bool xwaylandRunning() const { return m_xwayland != nullptr; }
};
