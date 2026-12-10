#include "execution.h"
#include "i18n.h"
#include "library.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QLoggingCategory>
#include <QSocketNotifier>

#include <cerrno>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <QStandardPaths>
#include <QTimer>

#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(logExec, "lblaunch.execution")

Execution::Execution(QObject *parent)
    : QObject(parent)
{
    // Leaving the shell: the game and its Xwayland are not orphaned.
    if (auto *app = QCoreApplication::instance())
        connect(app, &QCoreApplication::aboutToQuit, this, [this]() {
            if (m_pgid > 0) {
                ::kill(-static_cast<pid_t>(m_pgid), SIGTERM);
                ::kill(-static_cast<pid_t>(m_pgid), SIGCONT);
            }
            endXwayland();
        });
}

void Execution::signalGroup(int sig) const
{
    if (m_pgid > 0)
        ::kill(-static_cast<pid_t>(m_pgid), sig);
}

void Execution::setSuspended(bool s)
{
    if (s && !isRunning())
        s = false;
    if (s == m_suspended)
        return;
    m_suspended = s;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (s) {
        m_suspendedSince = now;
        signalGroup(SIGSTOP);
    } else {
        if (m_suspendedSince > 0)
            m_suspendedTime += now - m_suspendedSince;
        m_suspendedSince = 0;
        signalGroup(SIGCONT);
    }
    qCInfo(logExec) << (s ? "suspended" : "resumed") << m_id;
    emit suspendedChanged();
}

Execution::~Execution()
{
    close();
}

Execution *Execution::instance()
{
    static Execution *single = new Execution(nullptr);
    return single;
}

Execution *Execution::create(QQmlEngine *, QJSEngine *)
{
    auto *e = instance();
    QJSEngine::setObjectOwnership(e, QJSEngine::CppOwnership);
    return e;
}

void Execution::setSocketWayland(const QString &s)
{
    if (s != m_socket) {
        m_socket = s;
        emit socketWaylandChanged();
    }
}

bool Execution::compositorAvailable() const
{
    if (qEnvironmentVariableIsSet("LBLAUNCH_NO_COMPOSITOR"))
        return false;
    const QString p = QGuiApplication::platformName();
    return p != QLatin1String("offscreen") && p != QLatin1String("minimal");
}

QProcessEnvironment Execution::environment(const QProcessEnvironment &base, const QString &socket, const QString &display)
{
    QProcessEnvironment env = base;
    env.insert(QStringLiteral("WAYLAND_DISPLAY"), socket);
    env.insert(QStringLiteral("XDG_SESSION_TYPE"), QStringLiteral("wayland"));
    if (display.isEmpty())
        env.remove(QStringLiteral("DISPLAY"));
    else
        env.insert(QStringLiteral("DISPLAY"), display);
    // Libraries that choose on their own: Wayland first, X11 as a fallback.
    env.insert(QStringLiteral("SDL_VIDEODRIVER"), QStringLiteral("wayland,x11"));
    env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("wayland;xcb"));
    env.insert(QStringLiteral("GDK_BACKEND"), QStringLiteral("wayland,x11"));
    env.insert(QStringLiteral("MOZ_ENABLE_WAYLAND"), QStringLiteral("1"));
    env.insert(QStringLiteral("ELECTRON_OZONE_PLATFORM_HINT"), QStringLiteral("auto"));
    // The shell's own variables that do not apply to the game (LBLAUNCH_NAV_
    // ones are for the browser, for the tests).
    for (const QString &k : env.keys())
        if (k.startsWith(QLatin1String("LBLAUNCH_")) && !k.startsWith(QLatin1String("LBLAUNCH_NAV_")))
            env.remove(k);
    env.remove(QStringLiteral("QT_QUICK_BACKEND"));
    env.remove(QStringLiteral("QT_WAYLAND_DISABLE_WINDOWDECORATION"));
    return env;
}

int Execution::prepareXDisplay()
{
    if (QStandardPaths::findExecutable(QStringLiteral("Xwayland")).isEmpty() || m_socket.isEmpty())
        return -1;
    QDir().mkpath(QStringLiteral("/tmp/.X11-unix"));
    for (int n = 2; n < 64; ++n) {
        // Lock in the X convention: /tmp/.X<n>-lock with the pid in 10 columns.
        const QByteArray lock = QStringLiteral("/tmp/.X%1-lock").arg(n).toLocal8Bit();
        int fdLock = ::open(lock.constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0444);
        if (fdLock < 0) {
            // Stale lock (the owner died without cleaning up): it can be
            // reused.
            QFile f(QString::fromLocal8Bit(lock));
            const qint64 owner = f.open(QIODevice::ReadOnly) ? f.readAll().trimmed().toLongLong() : 0;
            if (owner <= 0 || ::kill(pid_t(owner), 0) == 0 || errno != ESRCH)
                continue;
            ::unlink(lock.constData());
            fdLock = ::open(lock.constData(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0444);
            if (fdLock < 0)
                continue;
        }
        const QByteArray pid = QByteArray::number(qint64(getpid())).rightJustified(10, ' ') + '\n';
        if (::write(fdLock, pid.constData(), pid.size()) < 0) { /* without the pid it is just less useful for diagnostics */ }
        ::close(fdLock);

        const QByteArray path = QStringLiteral("/tmp/.X11-unix/X%1").arg(n).toLocal8Bit();
        ::unlink(path.constData());
        QList<int> fds;
        for (const bool abstract : { true, false }) {
            const int fd = ::socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
            sockaddr_un end {};
            end.sun_family = AF_UNIX;
            socklen_t tam;
            if (abstract) {
                // "@/tmp/.X11-unix/X<n>": the first zero byte marks the abstract
                // socket.
                std::memcpy(end.sun_path + 1, path.constData(), path.size());
                tam = offsetof(sockaddr_un, sun_path) + 1 + path.size();
            } else {
                std::memcpy(end.sun_path, path.constData(), path.size() + 1);
                tam = sizeof end;
            }
            if (fd < 0 || ::bind(fd, reinterpret_cast<sockaddr *>(&end), tam) != 0 || ::listen(fd, 16) != 0) {
                if (fd >= 0)
                    ::close(fd);
                continue;
            }
            fds << fd;
        }
        if (fds.isEmpty()) {
            ::unlink(lock.constData());
            continue;
        }
        m_fdsX = fds;
        m_displayX = n;
        for (int fd : std::as_const(m_fdsX)) {
            auto *notice = new QSocketNotifier(fd, QSocketNotifier::Read, this);
            connect(notice, &QSocketNotifier::activated, this, &Execution::startXwayland);
            m_xWarnings << notice;
        }
        return n;
    }
    return -1;
}

void Execution::startXwayland()
{
    // First X11 client: now Xwayland starts, taking the sockets already open
    // (the connection waits in the queue until it accepts).
    qDeleteAll(m_xWarnings);
    m_xWarnings.clear();
    if (m_xwayland || m_displayX < 0)
        return;
    m_xwayland = new QProcess(this);
    m_xwayland->setProcessEnvironment(environment(QProcessEnvironment::systemEnvironment(), m_socket, QString()));
    const QList<int> fds = m_fdsX;
    m_xwayland->setChildProcessModifier([fds]() {
        for (int fd : fds)
            fcntl(fd, F_SETFD, 0); // the child inherits the listening sockets
    });
    QStringList args { QStringLiteral(":%1").arg(m_displayX) };
    for (int fd : fds)
        args << QStringLiteral("-listenfd") << QString::number(fd);
    // Rootful in full screen: the X11 game stays inside a single Wayland
    // window.
    args << QStringLiteral("-fullscreen") << QStringLiteral("-noreset") << QStringLiteral("-nolock");
    m_xwayland->start(QStandardPaths::findExecutable(QStringLiteral("Xwayland")), args);
    qCInfo(logExec) << "X11 client connected: Xwayland on" << args.first();
}

void Execution::endXwayland()
{
    qDeleteAll(m_xWarnings);
    m_xWarnings.clear();
    for (int fd : std::as_const(m_fdsX))
        ::close(fd);
    m_fdsX.clear();
    if (m_displayX >= 0) {
        ::unlink(QStringLiteral("/tmp/.X11-unix/X%1").arg(m_displayX).toLocal8Bit().constData());
        ::unlink(QStringLiteral("/tmp/.X%1-lock").arg(m_displayX).toLocal8Bit().constData());
        m_displayX = -1;
    }
    if (m_xwayland) {
        // No waiting: Xwayland is a client of this compositor and needs it
        // running to exit. The kill comes later, if it does not exit.
        QProcess *x = m_xwayland;
        m_xwayland = nullptr;
        x->terminate();
        QTimer::singleShot(3000, x, [x]() { x->kill(); });
        connect(x, &QProcess::finished, x, &QObject::deleteLater);
    }
}

bool Execution::launch(const QString &id)
{
    auto *b = Library::instance();
    QStringList cmd = b->command(id);
    // gamescope per game (software option): it becomes the client and opens the
    // game.
    if (!cmd.isEmpty() && b->usesGamescope(id))
        cmd = QStringList { QStringLiteral("gamescope"), QStringLiteral("-f"), QStringLiteral("--") } + cmd;
    if (cmd.isEmpty())
        return false;
    if (!startCommand(id, b->name(id), cmd))
        return false;
    b->markUsed(id);
    return true;
}

QString Execution::browserProgram() const
{
    const QString here = QCoreApplication::applicationDirPath();
    for (const QString &c : { here + QStringLiteral("/lblaunch-browser"), here + QStringLiteral("/../browser/lblaunch-browser") })
        if (QFileInfo(c).isExecutable())
            return QFileInfo(c).canonicalFilePath();
    return QStandardPaths::findExecutable(QStringLiteral("lblaunch-browser"));
}

bool Execution::startBrowser(const QString &address)
{
    const QString program = browserProgram();
    if (program.isEmpty()) {
        emit failed(trUi("The browser is not installed (package lblaunch-browser)."));
        return false;
    }
    QStringList cmd{ program };
    if (!address.isEmpty())
        cmd << address;
    return startCommand(QString::fromLatin1(browserId), QStringLiteral("Browser"), cmd);
}

bool Execution::startCommand(const QString &id, const QString &name, const QStringList &command)
{
    if (isRunning() || command.isEmpty())
        return false;
    m_id = id;
    m_name = name;
    m_command = command;
    emit currentStateChanged();
    // The browser is pure Wayland: without DISPLAY, Chromium does not start Xwayland
    // for nothing.
    openProcess(id == QLatin1String(browserId) ? -1 : prepareXDisplay());
    return true;
}

void Execution::openProcess(int display)
{
    m_process = new QProcess(this);
    m_process->setProcessEnvironment(environment(QProcessEnvironment::systemEnvironment(), m_socket,
                                               display >= 0 ? QStringLiteral(":%1").arg(display) : QString()));
    m_process->setWorkingDirectory(QDir::homePath());
    // Game output to a file, for debugging.
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation) + QStringLiteral("/lblaunch");
    QDir().mkpath(folder);
    m_process->setStandardOutputFile(folder + QStringLiteral("/game.log"));
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    // Its own process group: closing also takes the children (scripts, launchers).
    m_process->setChildProcessModifier([]() { setsid(); });
    connect(m_process, &QProcess::finished, this, [this](int code) { processFinished(code); });
    const QString name = m_name;
    connect(m_process, &QProcess::errorOccurred, this, [this, name](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            emit failed(trUi("Could not open %1.").arg(name));
            clearAll();
        }
    });
    m_process->start(m_command.first(), m_command.mid(1));
    m_pgid = m_process->processId();
    m_startPage = QDateTime::currentMSecsSinceEpoch();
    m_suspendedTime = 0;
    m_suspendedSince = 0;
    qCInfo(logExec) << "opening" << m_id << m_command << "Xwayland" << display;
}

bool Execution::gamePid(qint64 pid) const
{
    if (pid <= 0)
        return false;
    if (m_xwayland && m_xwayland->processId() == pid)
        return true;
    // Walks up the process tree until it finds the game's group.
    for (int i = 0; i < 32 && pid > 1; ++i) {
        if (pid == m_pgid)
            return true;
        QFile st(QStringLiteral("/proc/%1/stat").arg(pid));
        if (!st.open(QIODevice::ReadOnly))
            return false;
        const QByteArray row = st.readAll();
        // pid (comm) state ppid pgrp ...
        const QList<QByteArray> c = row.mid(row.lastIndexOf(')') + 2).split(' ');
        if (c.size() < 3)
            return false;
        if (c[2].toLongLong() == m_pgid)
            return true;
        pid = c[1].toLongLong();
    }
    return false;
}

void Execution::close()
{
    if (!isRunning())
        return;
    if (m_pgid > 0) {
        ::kill(-static_cast<pid_t>(m_pgid), SIGTERM);
        // While suspended, the game only handles SIGTERM after it wakes up.
        ::kill(-static_cast<pid_t>(m_pgid), SIGCONT);
        const qint64 group = m_pgid;
        // Whatever does not exit within 5 s is killed.
        QTimer::singleShot(5000, QCoreApplication::instance(), [group]() { ::kill(-static_cast<pid_t>(group), SIGKILL); });
    }
    endXwayland();
}

void Execution::processFinished(int code)
{
    const QString id = m_id;
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    if (m_suspendedSince > 0)
        m_suspendedTime += now - m_suspendedSince;
    if (m_startPage > 0)
        Library::instance()->registerTime(id, qMax<qint64>(0, now - m_startPage - m_suspendedTime) / 1000);
    m_startPage = 0;
    qCInfo(logExec) << "ended" << id << code;
    clearAll();
    emit ended(id, code);
}

void Execution::clearAll()
{
    endXwayland();
    if (m_process)
        m_process->deleteLater();
    m_process = nullptr;
    m_pgid = 0;
    m_suspendedSince = 0;
    if (m_suspended) {
        m_suspended = false;
        emit suspendedChanged();
    }
    if (!m_id.isEmpty()) {
        m_id.clear();
        m_name.clear();
        emit currentStateChanged();
    }
}
