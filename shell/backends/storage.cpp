#include "storage.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QJSEngine>
#include <QLocale>
#include <QPointer>
#include <QStandardPaths>
#include <QStorageInfo>
#include <QThreadPool>

namespace {
QVariantMap describeDisk(const QString &name, const QStorageInfo &d)
{
    const double total = d.bytesTotal();
    return { { QStringLiteral("name"), name },
             { QStringLiteral("free"), Storage::formatSize(d.bytesAvailable()) },
             { QStringLiteral("busy"), total > 0 ? (total - d.bytesAvailable()) / total : 0.0 } };
}

qint64 folderSize(const QString &path)
{
    qint64 sum = 0;
    QDirIterator it(path, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext())
        sum += it.nextFileInfo().size();
    return sum;
}
} // namespace

Storage::Storage(QObject *parent)
    : QObject(parent)
{
    refresh();
}

Storage *Storage::instance()
{
    static Storage *single = new Storage(nullptr);
    return single;
}

Storage *Storage::create(QQmlEngine *, QJSEngine *)
{
    auto *a = instance();
    QJSEngine::setObjectOwnership(a, QJSEngine::CppOwnership);
    return a;
}

QString Storage::formatSize(qint64 bytes)
{
    const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    const char *units[] = { "B", "KB", "MB", "GB", "TB" };
    double v = bytes;
    int u = 0;
    while (v >= 1000 && u < 4) {
        v /= 1000;
        ++u;
    }
    return br.toString(v, 'f', u == 0 ? 0 : 1) + QLatin1Char(' ') + QLatin1String(units[u]);
}

void Storage::refresh()
{
    // Discos.
    QVariantList disks;
    const QStorageInfo root = QStorageInfo::root();
    disks.append(describeDisk(QStringLiteral("Disco do sistema"), root));
    const QStorageInfo homeDir(QDir::homePath());
    if (homeDir.isValid() && homeDir.device() != root.device()) {
        disks.append(describeDisk(QStringLiteral("Pasta pessoal"), homeDir));
    } else {
        for (const QStorageInfo &d : QStorageInfo::mountedVolumes()) {
            const QString p = d.rootPath();
            if (d.isValid() && d.isReady() && !d.isReadOnly()
                && (p.startsWith(QLatin1String("/media/")) || p.startsWith(QLatin1String("/run/media/")) || p.startsWith(QLatin1String("/mnt/")))) {
                disks.append(describeDisk(d.displayName().isEmpty() ? QStringLiteral("Disco externo") : d.displayName(), d));
                break;
            }
        }
    }
    m_disks = disks;
    emit disksChanged();

    // Pastas padrão (XDG): somadas fora da thread da interface.
    struct Folder { QString name; QStandardPaths::StandardLocation local; };
    const QList<Folder> list = { { QStringLiteral("Capturas de tela"), QStandardPaths::PicturesLocation },
                                 { QStringLiteral("Vídeos"), QStandardPaths::MoviesLocation },
                                 { QStringLiteral("Downloads"), QStandardPaths::DownloadLocation } };
    QVariantList folders;
    QStringList paths;
    for (const auto &p : list) {
        const QString c = QStandardPaths::writableLocation(p.local);
        paths << c;
        folders.append(QVariantMap{ { QStringLiteral("name"), p.name }, { QStringLiteral("path"), c },
                                   { QStringLiteral("size"), QStringLiteral("…") } });
    }
    m_folders = folders;
    emit foldersChanged();

    QPointer<Storage> self(this);
    QThreadPool::globalInstance()->start([self, paths, folders]() mutable {
        for (int i = 0; i < paths.size(); ++i) {
            auto m = folders[i].toMap();
            m[QStringLiteral("size")] = formatSize(QDir(paths[i]).exists() ? folderSize(paths[i]) : 0);
            folders[i] = m;
        }
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, folders]() {
            if (!self) return;
            self->m_folders = folders;
            emit self->foldersChanged();
        });
    });
}
