#include "armazenamento.h"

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
QVariantMap descreverDisco(const QString &nome, const QStorageInfo &d)
{
    const double total = d.bytesTotal();
    return { { QStringLiteral("nome"), nome },
             { QStringLiteral("livre"), Armazenamento::formatarTamanho(d.bytesAvailable()) },
             { QStringLiteral("ocupado"), total > 0 ? (total - d.bytesAvailable()) / total : 0.0 } };
}

qint64 tamanhoDaPasta(const QString &caminho)
{
    qint64 soma = 0;
    QDirIterator it(caminho, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext())
        soma += it.nextFileInfo().size();
    return soma;
}
} // namespace

Armazenamento::Armazenamento(QObject *parent)
    : QObject(parent)
{
    atualizar();
}

Armazenamento *Armazenamento::instancia()
{
    static Armazenamento *unico = new Armazenamento(nullptr);
    return unico;
}

Armazenamento *Armazenamento::create(QQmlEngine *, QJSEngine *)
{
    auto *a = instancia();
    QJSEngine::setObjectOwnership(a, QJSEngine::CppOwnership);
    return a;
}

QString Armazenamento::formatarTamanho(qint64 bytes)
{
    const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    const char *unidades[] = { "B", "KB", "MB", "GB", "TB" };
    double v = bytes;
    int u = 0;
    while (v >= 1000 && u < 4) {
        v /= 1000;
        ++u;
    }
    return br.toString(v, 'f', u == 0 ? 0 : 1) + QLatin1Char(' ') + QLatin1String(unidades[u]);
}

void Armazenamento::atualizar()
{
    // Discos.
    QVariantList discos;
    const QStorageInfo raiz = QStorageInfo::root();
    discos.append(descreverDisco(QStringLiteral("Disco do sistema"), raiz));
    const QStorageInfo casa(QDir::homePath());
    if (casa.isValid() && casa.device() != raiz.device()) {
        discos.append(descreverDisco(QStringLiteral("Pasta pessoal"), casa));
    } else {
        for (const QStorageInfo &d : QStorageInfo::mountedVolumes()) {
            const QString p = d.rootPath();
            if (d.isValid() && d.isReady() && !d.isReadOnly()
                && (p.startsWith(QLatin1String("/media/")) || p.startsWith(QLatin1String("/run/media/")) || p.startsWith(QLatin1String("/mnt/")))) {
                discos.append(descreverDisco(d.displayName().isEmpty() ? QStringLiteral("Disco externo") : d.displayName(), d));
                break;
            }
        }
    }
    m_discos = discos;
    emit discosChanged();

    // Pastas padrão (XDG): somadas fora da thread da interface.
    struct Pasta { QString nome; QStandardPaths::StandardLocation local; };
    const QList<Pasta> lista = { { QStringLiteral("Capturas de tela"), QStandardPaths::PicturesLocation },
                                 { QStringLiteral("Vídeos"), QStandardPaths::MoviesLocation },
                                 { QStringLiteral("Downloads"), QStandardPaths::DownloadLocation } };
    QVariantList pastas;
    QStringList caminhos;
    for (const auto &p : lista) {
        const QString c = QStandardPaths::writableLocation(p.local);
        caminhos << c;
        pastas.append(QVariantMap{ { QStringLiteral("nome"), p.nome }, { QStringLiteral("caminho"), c },
                                   { QStringLiteral("tamanho"), QStringLiteral("…") } });
    }
    m_pastas = pastas;
    emit pastasChanged();

    QPointer<Armazenamento> eu(this);
    QThreadPool::globalInstance()->start([eu, caminhos, pastas]() mutable {
        for (int i = 0; i < caminhos.size(); ++i) {
            auto m = pastas[i].toMap();
            m[QStringLiteral("tamanho")] = formatarTamanho(QDir(caminhos[i]).exists() ? tamanhoDaPasta(caminhos[i]) : 0);
            pastas[i] = m;
        }
        QMetaObject::invokeMethod(QCoreApplication::instance(), [eu, pastas]() {
            if (!eu) return;
            eu->m_pastas = pastas;
            emit eu->pastasChanged();
        });
    });
}
