#include "gallery.h"
#include "library.h"
#include "captures.h"
#include "recording.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImageReader>
#include <QJSEngine>
#include <QLocale>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

Gallery::Gallery(const QStringList &folders, QObject *parent)
    : QObject(parent)
    , m_folders(folders)
{
    m_delay.setSingleShot(true);
    m_delay.setInterval(400);
    connect(&m_delay, &QTimer::timeout, this, &Gallery::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_delay, qOverload<>(&QTimer::start));
}

Gallery *Gallery::instance()
{
    static Gallery *single = [] {
        QStringList folders { Captures::folder() };
        const QString videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (!videos.isEmpty() && !folders.contains(videos))
            folders << videos;
        auto *g = new Gallery(folders, nullptr);
        // The screenshot was just saved: it shows up right away.
        QObject::connect(Captures::instance(), &Captures::saved, g, &Gallery::refresh);
        QObject::connect(Recording::instance(), &Recording::saved, g, &Gallery::refresh);
        g->refresh();
        return g;
    }();
    return single;
}

Gallery *Gallery::create(QQmlEngine *, QJSEngine *)
{
    auto *g = instance();
    QJSEngine::setObjectOwnership(g, QJSEngine::CppOwnership);
    return g;
}

bool Gallery::isImage(const QString &file)
{
    static const QRegularExpression re(QStringLiteral("\\.(png|jpe?g|webp)$"), QRegularExpression::CaseInsensitiveOption);
    return re.match(file).hasMatch();
}

bool Gallery::isVideo(const QString &file)
{
    static const QRegularExpression re(QStringLiteral("\\.(mp4|webm|mkv)$"), QRegularExpression::CaseInsensitiveOption);
    return re.match(file).hasMatch();
}

QString Gallery::fileOrigin(const QString &file)
{
    static const QRegularExpression re(QStringLiteral("^(.+)_\\d{4}-\\d{2}-\\d{2}_\\d{2}-\\d{2}-\\d{2}(-\\d{3})?\\.\\w+$"));
    const auto m = re.match(QFileInfo(file).fileName());
    return m.hasMatch() ? m.captured(1) : QString();
}

void Gallery::refresh()
{
    struct Item { QVariantMap map; QDateTime when; };
    QList<Item> list;
    QStringList watched;
    const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    for (const QString &folder : std::as_const(m_folders)) {
        if (!QDir(folder).exists())
            continue;
        watched << folder;
        // Only the first level: subfolders of Pictures belong to the user, not to
        // the Gallery.
        QDirIterator it(folder, QDir::Files);
        while (it.hasNext()) {
            const QFileInfo f(it.next());
            const bool video = isVideo(f.fileName());
            if (!video && !isImage(f.fileName()))
                continue;
            const QString origin = fileOrigin(f.fileName());
            QString name = QStringLiteral("Lobby");
            // "Aspis_..." are screenshots from the project's old name.
            if (!origin.isEmpty() && origin != QLatin1String("Lobby") && origin != QLatin1String("Aspis")) {
                const QString n = Library::instance()->name(origin);
                name = n.isEmpty() ? origin : n;
            }
            const QDateTime when = f.lastModified();
            list.append({ { { QStringLiteral("path"), f.absoluteFilePath() },
                             { QStringLiteral("url"), QUrl::fromLocalFile(f.absoluteFilePath()).toString() },
                             { QStringLiteral("name"), name },
                             { QStringLiteral("origin"), origin.isEmpty() ? QStringLiteral("Lobby") : origin },
                             { QStringLiteral("data"), br.toString(when, QStringLiteral("dd/MM/yyyy HH:mm")) },
                             { QStringLiteral("video"), video },
                             { QStringLiteral("thumbnail"), video && QFileInfo::exists(Recording::thumbnail(f.fileName()))
                                   ? QUrl::fromLocalFile(Recording::thumbnail(f.fileName())).toString() : QString() } },
                           when });
        }
    }
    std::sort(list.begin(), list.end(), [](const Item &a, const Item &b) { return a.when > b.when; });
    QVariantList items;
    for (const Item &i : std::as_const(list))
        items << i.map;
    if (!m_watcher.directories().isEmpty())
        m_watcher.removePaths(m_watcher.directories());
    if (!watched.isEmpty())
        m_watcher.addPaths(watched);
    if (items != m_items) {
        m_items = items;
        emit itemsChanged();
    }
}

bool Gallery::deleteItem(const QStringList &paths)
{
    bool all = true;
    for (const QString &c : paths) {
        // Only what is in the Gallery.
        bool known = false;
        for (const QVariant &v : std::as_const(m_items))
            known = known || v.toMap().value(QStringLiteral("path")).toString() == c;
        if (!known || !(QFile::moveToTrash(c) || QFile::remove(c)))
            all = false;
        else if (isVideo(c))
            QFile::remove(Recording::thumbnail(c));
    }
    refresh();
    return all;
}

QVariantMap Gallery::details(const QString &path) const
{
    const QFileInfo f(path);
    QVariantMap d;
    d[QStringLiteral("file")] = f.fileName();
    d[QStringLiteral("folder")] = f.absolutePath();
    const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    d[QStringLiteral("size")] = br.formattedDataSize(f.size(), 1, QLocale::DataSizeTraditionalFormat);
    const QSize s = QImageReader(path).size();
    d[QStringLiteral("resolution")] = s.isValid() ? QStringLiteral("%1 × %2").arg(s.width()).arg(s.height()) : QString();
    return d;
}
