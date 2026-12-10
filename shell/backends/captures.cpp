#include "captures.h"

#include <QDateTime>
#include <QDir>
#include <QImage>
#include <QJSEngine>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThreadPool>

Captures::Captures(QObject *parent)
    : QObject(parent)
{
}

Captures *Captures::instance()
{
    static Captures *single = new Captures(nullptr);
    return single;
}

Captures *Captures::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instance();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

QString Captures::folder()
{
    // Testes e desenvolvimento: outra pasta.
    if (const QString p = qEnvironmentVariable("LBLAUNCH_SCREENSHOTS_DIR"); !p.isEmpty())
        return p;
    const QString images = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return images.isEmpty() ? QDir::homePath() : images;
}

QString Captures::buildFileName(const QString &origin, const QDateTime &when)
{
    QString base = origin.isEmpty() ? QStringLiteral("Lobby") : origin;
    base.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9._-]+")), QStringLiteral("-"));
    return base + QLatin1Char('_') + when.toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss-zzz")) + QStringLiteral(".png");
}

bool Captures::capture(QQuickWindow *win, const QString &origin)
{
    if (!win || m_saving)
        return false;
    // grabWindow desenha a cena de novo, com as superfícies dos clientes.
    const QImage image = win->grabWindow();
    if (image.isNull()) {
        emit failed(QStringLiteral("Não foi possível capturar a tela."));
        return false;
    }
    const QString dir = m_folder.isEmpty() ? folder() : m_folder;
    const QString file = dir + QLatin1Char('/') + buildFileName(origin, QDateTime::currentDateTime());
    m_saving = true;
    emit savingChanged();
    QThreadPool::globalInstance()->start([this, image, dir, file]() {
        QDir().mkpath(dir);
        const bool ok = image.save(file, "PNG");
        QMetaObject::invokeMethod(this, [this, ok, file]() {
            m_saving = false;
            emit savingChanged();
            if (ok)
                emit saved(file);
            else
                emit failed(QStringLiteral("Não foi possível salvar a captura."));
        }, Qt::QueuedConnection);
    });
    return true;
}
