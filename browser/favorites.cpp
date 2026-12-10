#include "favorites.h"
#include "i18n.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

#include <unistd.h>

namespace {
QString appFolder()
{
    // ~/.local/share/lblaunch/lblaunch-browser (the browser's
    // organization/application).
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/lblaunch/lblaunch-browser");
}

QSettings setting()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch-browser"));
}
} // namespace

Favorites::Favorites(const QString &file, QObject *parent)
    : QObject(parent)
    , m_file(file.isEmpty() ? appFolder() + QStringLiteral("/favorites.json") : file)
{
    QFile f(m_file);
    if (f.open(QIODevice::ReadOnly))
        for (const QJsonValue &v : QJsonDocument::fromJson(f.readAll()).array())
            if (v.isObject() && !v[QStringLiteral("address")].toString().isEmpty())
                m_list.append(v.toObject().toVariantMap());
    // Until December 2026 the file was favoritos.json, with Portuguese keys.
    QFile old(appFolder() + QStringLiteral("/favoritos.json"));
    if (file.isEmpty() && !f.exists() && old.open(QIODevice::ReadOnly)) {
        for (const QJsonValue &v : QJsonDocument::fromJson(old.readAll()).array()) {
            const QString address = v[QStringLiteral("endereco")].toString();
            if (!address.isEmpty())
                m_list.append(QVariantMap{ { QStringLiteral("title"), v[QStringLiteral("titulo")].toString() },
                                           { QStringLiteral("address"), address } });
        }
        save();
        old.close();
        old.remove();
    }
}

bool Favorites::has(const QString &address) const
{
    for (const QVariant &v : m_list)
        if (v.toMap().value(QStringLiteral("address")).toString() == address)
            return true;
    return false;
}

void Favorites::add(const QString &title, const QString &address)
{
    if (address.isEmpty() || address.startsWith(QLatin1String("qrc:")))
        return;
    for (qsizetype i = 0; i < m_list.size(); ++i)
        if (m_list.at(i).toMap().value(QStringLiteral("address")).toString() == address) {
            m_list.removeAt(i);
            break;
        }
    m_list.prepend(QVariantMap{ { QStringLiteral("title"), title.isEmpty() ? address : title },
                                 { QStringLiteral("address"), address } });
    save();
    emit listChanged();
}

void Favorites::remove(const QString &address)
{
    for (qsizetype i = 0; i < m_list.size(); ++i)
        if (m_list.at(i).toMap().value(QStringLiteral("address")).toString() == address) {
            m_list.removeAt(i);
            save();
            emit listChanged();
            return;
        }
}

void Favorites::save() const
{
    QDir().mkpath(QFileInfo(m_file).absolutePath());
    QJsonArray a;
    for (const QVariant &v : m_list)
        a.append(QJsonObject::fromVariantMap(v.toMap()));
    QSaveFile f(m_file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(a).toJson());
        f.commit();
    }
}

// --- DadosNavegacao -------------------------------------------------------------

QString NavigationData::dataFolder()
{
    return appFolder() + QStringLiteral("/QtWebEngine/lblaunch");
}

QString NavigationData::cacheFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
        + QStringLiteral("/lblaunch/lblaunch-browser/QtWebEngine/lblaunch");
}

void NavigationData::clearIfRequested()
{
    QSettings c = setting();
    if (!c.value(QStringLiteral("browser/clearOnOpen"), false).toBool())
        return;
    QDir(dataFolder()).removeRecursively();
    QDir(cacheFolder()).removeRecursively();
    c.remove(QStringLiteral("browser/clearOnOpen"));
    c.sync();
}

void NavigationData::clearAndReopen(const QString &currentAddress)
{
    {
        QSettings c = setting();
        c.setValue(QStringLiteral("browser/clearOnOpen"), true);
        c.setValue(QStringLiteral("browser/noticeOnOpen"), trUi("Browsing data was deleted."));
        c.sync();
    }
    // Mesmo processo (o shell continua vendo o mesmo programa aberto).
    const QByteArray program = QCoreApplication::applicationFilePath().toLocal8Bit();
    const QByteArray address = currentAddress.toLocal8Bit();
    if (address.isEmpty() || address.startsWith("qrc:")) {
        char *const args[] = { const_cast<char *>(program.constData()), nullptr };
        ::execv(program.constData(), args);
    } else {
        char *const args[] = { const_cast<char *>(program.constData()), const_cast<char *>(address.constData()), nullptr };
        ::execv(program.constData(), args);
    }
    // If exec fails, deletes it the next time it opens.
    QCoreApplication::quit();
}
