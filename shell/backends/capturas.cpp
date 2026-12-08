#include "capturas.h"

#include <QDateTime>
#include <QDir>
#include <QImage>
#include <QJSEngine>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QThreadPool>

Capturas::Capturas(QObject *parent)
    : QObject(parent)
{
}

Capturas *Capturas::instancia()
{
    static Capturas *unica = new Capturas(nullptr);
    return unica;
}

Capturas *Capturas::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instancia();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

QString Capturas::pasta()
{
    // Testes e desenvolvimento: outra pasta.
    if (const QString p = qEnvironmentVariable("LBLAUNCH_PASTA_CAPTURAS"); !p.isEmpty())
        return p;
    const QString imagens = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return imagens.isEmpty() ? QDir::homePath() : imagens;
}

QString Capturas::nomeDoArquivo(const QString &origem, const QDateTime &quando)
{
    QString base = origem.isEmpty() ? QStringLiteral("Lobby") : origem;
    base.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9._-]+")), QStringLiteral("-"));
    return base + QLatin1Char('_') + quando.toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss-zzz")) + QStringLiteral(".png");
}

bool Capturas::capturar(QQuickWindow *janela, const QString &origem)
{
    if (!janela || m_salvando)
        return false;
    // grabWindow desenha a cena de novo, com as superfícies dos clientes.
    const QImage imagem = janela->grabWindow();
    if (imagem.isNull()) {
        emit falhou(QStringLiteral("Não foi possível capturar a tela."));
        return false;
    }
    const QString dir = m_pasta.isEmpty() ? pasta() : m_pasta;
    const QString arquivo = dir + QLatin1Char('/') + nomeDoArquivo(origem, QDateTime::currentDateTime());
    m_salvando = true;
    emit salvandoChanged();
    QThreadPool::globalInstance()->start([this, imagem, dir, arquivo]() {
        QDir().mkpath(dir);
        const bool ok = imagem.save(arquivo, "PNG");
        QMetaObject::invokeMethod(this, [this, ok, arquivo]() {
            m_salvando = false;
            emit salvandoChanged();
            if (ok)
                emit salva(arquivo);
            else
                emit falhou(QStringLiteral("Não foi possível salvar a captura."));
        }, Qt::QueuedConnection);
    });
    return true;
}
