#include "library.h"
#include "i18n.h"

#include <QColor>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QJSEngine>
#include <QLocale>
#include <QProcess>
#include <QThreadPool>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <algorithm>

namespace {
QSettings &config()
{
    static QSettings s(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch"));
    return s;
}

// Undoes the .desktop value escapes (\s \n \t \\).
QString unescape(const QString &v)
{
    QString r;
    r.reserve(v.size());
    for (int i = 0; i < v.size(); ++i) {
        if (v[i] == QLatin1Char('\\') && i + 1 < v.size()) {
            const QChar c = v[++i];
            r += c == QLatin1Char('s') ? QChar(' ') : c == QLatin1Char('n') ? QChar('\n') : c == QLatin1Char('t') ? QChar('\t') : c;
        } else {
            r += v[i];
        }
    }
    return r;
}
} // namespace

Library::Library(const QStringList &dataFolders, QObject *parent)
    : QObject(parent)
    , m_folders(dataFolders)
{
    // A game was installed or removed: reload (with a short pause for the installer
    // to finish).
    auto *delay = new QTimer(this);
    delay->setSingleShot(true);
    delay->setInterval(1500);
    connect(delay, &QTimer::timeout, this, &Library::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, delay, qOverload<>(&QTimer::start));
    refresh();
}

Library *Library::instance()
{
    static Library *single = new Library(defaultFolders(), nullptr);
    return single;
}

Library *Library::create(QQmlEngine *, QJSEngine *)
{
    auto *b = instance();
    QJSEngine::setObjectOwnership(b, QJSEngine::CppOwnership);
    return b;
}

QStringList Library::defaultFolders()
{
    QStringList folders;
    const QString homeDir = qEnvironmentVariable("XDG_DATA_HOME", QDir::homePath() + QStringLiteral("/.local/share"));
    folders << homeDir << homeDir + QStringLiteral("/flatpak/exports/share") << QStringLiteral("/var/lib/flatpak/exports/share");
    const QString dirs = qEnvironmentVariable("XDG_DATA_DIRS", QStringLiteral("/usr/local/share:/usr/share"));
    for (const QString &d : dirs.split(QLatin1Char(':'), Qt::SkipEmptyParts))
        if (!folders.contains(d))
            folders << d;
    return folders;
}

QStringList Library::clearCommand(const QString &exec)
{
    QStringList parts = QProcess::splitCommand(exec);
    QStringList r;
    for (QString p : parts) {
        // Field codes on their own are dropped; inside an argument, too.
        static const QStringList codes = { QStringLiteral("%f"), QStringLiteral("%F"), QStringLiteral("%u"), QStringLiteral("%U"),
                                             QStringLiteral("%i"), QStringLiteral("%c"), QStringLiteral("%k"), QStringLiteral("%d"),
                                             QStringLiteral("%D"), QStringLiteral("%n"), QStringLiteral("%N"), QStringLiteral("%v"),
                                             QStringLiteral("%m") };
        if (codes.contains(p))
            continue;
        for (const QString &c : codes)
            p.remove(c);
        p.replace(QStringLiteral("%%"), QStringLiteral("%"));
        r << p;
    }
    return r;
}

DesktopInput Library::readDesktop(const QByteArray &content, const QString &id)
{
    DesktopInput e;
    e.id = id;
    QHash<QString, QString> keys;
    bool inSection = false;
    for (const QByteArray &raw : content.split('\n')) {
        const QString row = QString::fromUtf8(raw).trimmed();
        if (row.isEmpty() || row.startsWith(QLatin1Char('#')))
            continue;
        if (row.startsWith(QLatin1Char('['))) {
            inSection = row == QLatin1String("[Desktop Entry]");
            continue;
        }
        const int equal = row.indexOf(QLatin1Char('='));
        if (!inSection || equal <= 0)
            continue;
        keys.insert(row.left(equal).trimmed(), row.mid(equal + 1).trimmed());
    }
    // Name in the interface language (e.g. Name[pt_BR], then Name[pt]), else Name.
    const QString lang = uiLanguage();
    const QString plain = keys.value(QStringLiteral("Name"));
    e.name = unescape(lang.isEmpty() ? plain
                                     : keys.value(QStringLiteral("Name[%1]").arg(lang),
                                                  keys.value(QStringLiteral("Name[%1]").arg(lang.left(2)), plain)));
    e.command = clearCommand(keys.value(QStringLiteral("Exec")));
    e.icon = unescape(keys.value(QStringLiteral("Icon")));
    e.categories = keys.value(QStringLiteral("Categories")).split(QLatin1Char(';'), Qt::SkipEmptyParts);
    const auto isTrue = [&](const char *k) { return keys.value(QString::fromLatin1(k)).compare(QLatin1String("true"), Qt::CaseInsensitive) == 0; };
    bool ok = keys.value(QStringLiteral("Type")) == QLatin1String("Application") && !isTrue("NoDisplay") && !isTrue("Hidden")
              && !isTrue("Terminal") && !e.command.isEmpty() && !e.name.isEmpty();
    const QString tryExec = keys.value(QStringLiteral("TryExec"));
    if (ok && !tryExec.isEmpty())
        ok = QFileInfo(tryExec).isAbsolute() ? QFileInfo(tryExec).isExecutable() : !QStandardPaths::findExecutable(tryExec).isEmpty();
    e.valid = ok;
    return e;
}

bool Library::isGame(const DesktopInput &e)
{
    return e.valid && (e.categories.contains(QLatin1String("Game")) || e.categories.contains(QLatin1String("Emulator")));
}

QString Library::findIcon(const QString &name) const
{
    if (name.isEmpty())
        return {};
    if (QFileInfo(name).isAbsolute())
        return QFileInfo::exists(name) ? name : QString();
    static const QStringList sizes = { QStringLiteral("256x256"), QStringLiteral("512x512"), QStringLiteral("scalable"),
                                          QStringLiteral("192x192"), QStringLiteral("128x128"), QStringLiteral("96x96"),
                                          QStringLiteral("64x64"), QStringLiteral("48x48") };
    static const QStringList extensions = { QStringLiteral(".png"), QStringLiteral(".svg") };
    for (const QString &tam : sizes)
        for (const QString &folder : m_folders)
            for (const QString &ext : extensions) {
                const QString c = folder + QStringLiteral("/icons/hicolor/") + tam + QStringLiteral("/apps/") + name + ext;
                if (QFileInfo::exists(c))
                    return c;
            }
    for (const QString &ext : { QStringLiteral(".png"), QStringLiteral(".svg"), QStringLiteral(".xpm") }) {
        const QString c = QStringLiteral("/usr/share/pixmaps/") + name + ext;
        if (QFileInfo::exists(c))
            return c;
    }
    return {};
}

QString Library::iconColor(const QString &file)
{
    if (file.isEmpty())
        return QStringLiteral("#3A3A40");
    if (m_colors.contains(file))
        return m_colors.value(file);
    // Average of the icon's visible colors, darkened for the tile background.
    QImageReader reader(file);
    reader.setScaledSize(QSize(32, 32));
    const QImage img = reader.read().convertToFormat(QImage::Format_ARGB32);
    double r = 0, g = 0, b = 0, weight = 0;
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) {
            const QColor c = QColor::fromRgba(img.pixel(x, y));
            const double a = c.alphaF() * (0.2 + c.hsvSaturationF()); // vivid colors weigh more
            r += c.redF() * a;
            g += c.greenF() * a;
            b += c.blueF() * a;
            weight += a;
        }
    QColor colorValue = weight > 0 ? QColor::fromRgbF(r / weight, g / weight, b / weight) : QColor(0x3A, 0x3A, 0x40);
    float h, s, v;
    colorValue.getHsvF(&h, &s, &v);
    colorValue = QColor::fromHsvF(h < 0 ? 0 : h, qMin(s, 0.75f), qBound(0.25f, v * 0.7f, 0.55f));
    const QString name = colorValue.name();
    m_colors.insert(file, name);
    return name;
}

void Library::refresh()
{
    // The first one with the same id wins (home folder before the system).
    m_inputs.clear();
    QStringList watched;
    for (const QString &folder : std::as_const(m_folders)) {
        const QString apps = folder + QStringLiteral("/applications");
        if (!QDir(apps).exists())
            continue;
        watched << apps;
        QDirIterator it(apps, { QStringLiteral("*.desktop") }, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString path = it.next();
            // Default id: relative path with / replaced by -.
            QString id = QDir(apps).relativeFilePath(path);
            id.chop(8);
            id.replace(QLatin1Char('/'), QLatin1Char('-'));
            if (m_inputs.contains(id))
                continue;
            QFile f(path);
            if (!f.open(QIODevice::ReadOnly))
                continue;
            DesktopInput e = readDesktop(f.readAll(), id);
            e.file = path;
            m_inputs.insert(id, e);
        }
    }
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    if (!watched.isEmpty())
        m_watcher.addPaths(watched);

    struct Item { QVariantMap map; qint64 use; };
    QList<Item> items;
    QSettings &cfg = config();
    for (const DesktopInput &e : std::as_const(m_inputs)) {
        if (!isGame(e))
            continue;
        const QString icon = findIcon(e.icon);
        items.append({ { { QStringLiteral("id"), e.id },
                         { QStringLiteral("name"), e.name },
                         { QStringLiteral("icon"), icon.isEmpty() ? QString() : QUrl::fromLocalFile(icon).toString() },
                         { QStringLiteral("colorValue"), iconColor(icon) } },
                       cfg.value(QStringLiteral("library/lastUsed/") + e.id, 0).toLongLong() });
    }
    std::sort(items.begin(), items.end(), [](const Item &a, const Item &b) {
        if (a.use != b.use)
            return a.use > b.use;
        return QString::localeAwareCompare(a.map.value(QStringLiteral("name")).toString(), b.map.value(QStringLiteral("name")).toString()) < 0;
    });
    QVariantList list;
    for (const Item &i : items)
        list.append(i.map);
    if (list != m_games) {
        m_games = list;
        emit gamesChanged();
    }
}

QStringList Library::command(const QString &id) const
{
    return m_inputs.value(id).command;
}

QString Library::name(const QString &id) const
{
    return m_inputs.value(id).name;
}

void Library::markUsed(const QString &id)
{
    config().setValue(QStringLiteral("library/lastUsed/") + id, QDateTime::currentSecsSinceEpoch());
    config().sync();
    refresh();
}

// --- Software options
// ---------------------------------------------------------

namespace {
QString run(const QString &program, const QStringList &args, int ms = 3000)
{
    QProcess p;
    p.start(program, args);
    if (!p.waitForFinished(ms) || p.exitStatus() != QProcess::NormalExit)
        return QString();
    return QString::fromUtf8(p.readAllStandardOutput());
}
}

QString Library::dataFolder(const QString &id, const QStringList &command, const QString &home)
{
    QStringList names { id };
    if (!command.isEmpty())
        names << QFileInfo(command.first()).fileName();
    for (const QString &n : std::as_const(names)) {
        if (n.isEmpty())
            continue;
        for (const QString &base : { home + QStringLiteral("/.local/share/"), home + QStringLiteral("/.config/"), home + QStringLiteral("/.") }) {
            if (QFileInfo(base + n).isDir())
                return base + n;
        }
    }
    return QString();
}

QPair<QString, QString> Library::readPolicy(const QString &output)
{
    // "  Instalado: 0.6.3-3" / "  Installed: ..." e "  Candidato: ..." / "  Candidate: ..."
    QString installed, candidate;
    for (const QString &row : output.split(QLatin1Char('\n'))) {
        const QString l = row.trimmed();
        const int colon = l.indexOf(QLatin1Char(':'));
        if (colon < 0)
            continue;
        const QString key = l.left(colon), value = l.mid(colon + 1).trimmed();
        if (installed.isEmpty() && (key == QLatin1String("Instalado") || key == QLatin1String("Installed")))
            installed = value;
        else if (candidate.isEmpty() && (key == QLatin1String("Candidato") || key == QLatin1String("Candidate")))
            candidate = value;
    }
    return { installed, candidate };
}

void Library::loadDetails(const QString &id)
{
    const DesktopInput e = m_inputs.value(id);
    QThreadPool::globalInstance()->start([this, e]() {
        QVariantMap d;
        d[QStringLiteral("command")] = e.command.join(QLatin1Char(' '));
        d[QStringLiteral("file")] = e.file;
        QString origin = trUi("System shortcut");
        QString package, version, candidate;
        if (e.file.contains(QLatin1String("/flatpak/"))) {
            origin = QStringLiteral("Flatpak");
        } else if (e.command.value(0) == QLatin1String("steam") || e.command.join(QLatin1Char(' ')).contains(QLatin1String("steam://"))) {
            origin = QStringLiteral("Steam");
        } else {
            // Debian package
            QString targetItem = QStandardPaths::findExecutable(e.command.value(0));
            if (!targetItem.isEmpty())
                targetItem = QFileInfo(targetItem).canonicalFilePath();
            for (const QString &fileObj : { targetItem, e.file }) {
                if (fileObj.isEmpty())
                    continue;
                const QString output = run(QStringLiteral("dpkg"), { QStringLiteral("-S"), fileObj });
                const int colon = output.indexOf(QLatin1Char(':'));
                if (colon > 0) {
                    package = output.left(colon).split(QLatin1Char(',')).first().trimmed();
                    break;
                }
            }
            if (!package.isEmpty()) {
                origin = trUi("Debian package");
                const auto [inst, cand] = readPolicy(run(QStringLiteral("apt-cache"), { QStringLiteral("policy"), package }, 5000));
                version = inst;
                candidate = cand;
            }
        }
        d[QStringLiteral("origin")] = origin;
        d[QStringLiteral("package")] = package;
        d[QStringLiteral("version")] = version;
        d[QStringLiteral("candidate")] = candidate;
        d[QStringLiteral("dataFolder")] = dataFolder(e.id, e.command, QDir::homePath());
        const QString id = e.id;
        QMetaObject::invokeMethod(this, [this, id, d]() { emit detailsReady(id, d); }, Qt::QueuedConnection);
    });
}

void Library::uninstall(const QString &id, const QString &package)
{
    if (package.isEmpty()) {
        emit uninstallDone(id, false, trUi("This software did not come from a system package and cannot be deleted here."));
        return;
    }
    auto *p = new QProcess(this);
    // pkexec uses the polkit agent of the shell itself (the password card).
    p->start(QStringLiteral("pkexec"), { QStringLiteral("/usr/bin/apt-get"), QStringLiteral("remove"), QStringLiteral("-y"), package });
    connect(p, &QProcess::finished, this, [this, p, id](int code, QProcess::ExitStatus status) {
        p->deleteLater();
        const bool ok = status == QProcess::NormalExit && code == 0;
        // 126/127: password cancelled or denied.
        emit uninstallDone(id, ok, ok ? trUi("The software was deleted. Saved data was kept.")
                                               : code == 126 || code == 127 ? QString()
                                                                                : trUi("Could not delete the software."));
        if (ok)
            refresh();
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, id](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            p->deleteLater();
            emit uninstallDone(id, false, trUi("Could not delete the software (pkexec not found)."));
        }
    });
}

bool Library::gamescopeInstalled() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("gamescope")).isEmpty();
}

bool Library::usesGamescope(const QString &id) const
{
    return gamescopeInstalled() && config().value(QStringLiteral("library/gamescope/") + id, false).toBool();
}

void Library::setGamescope(const QString &id, bool use)
{
    config().setValue(QStringLiteral("library/gamescope/") + id, use);
}

// --- Play history
// ---------------------------------------------------------------

void Library::registerTime(const QString &id, qint64 seconds)
{
    if (id.isEmpty() || seconds <= 0)
        return;
    const QString key = QStringLiteral("library/playtime/") + id;
    config().setValue(key, config().value(key, 0).toLongLong() + seconds);
    ++m_historyRevision;
    emit historyChanged();
}

QVariantList Library::history(int) const
{
    QSettings &cfg = config();
    QVariantList list;
    // m_games already comes from the last used to the first.
    for (const QVariant &v : m_games) {
        QVariantMap j = v.toMap();
        const qint64 s = cfg.value(QStringLiteral("library/playtime/") + j.value(QStringLiteral("id")).toString(), 0).toLongLong();
        if (s <= 0)
            continue;
        j[QStringLiteral("seconds")] = s;
        list << j;
    }
    return list;
}

void Library::deleteHistory()
{
    config().remove(QStringLiteral("library/playtime"));
    ++m_historyRevision;
    emit historyChanged();
}
