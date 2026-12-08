#include "galeria.h"
#include "biblioteca.h"
#include "capturas.h"
#include "gravacao.h"

#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImageReader>
#include <QJSEngine>
#include <QLocale>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

Galeria::Galeria(const QStringList &pastas, QObject *parent)
    : QObject(parent)
    , m_pastas(pastas)
{
    m_atraso.setSingleShot(true);
    m_atraso.setInterval(400);
    connect(&m_atraso, &QTimer::timeout, this, &Galeria::atualizar);
    connect(&m_vigia, &QFileSystemWatcher::directoryChanged, &m_atraso, qOverload<>(&QTimer::start));
}

Galeria *Galeria::instancia()
{
    static Galeria *unica = [] {
        QStringList pastas { Capturas::pasta() };
        const QString videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
        if (!videos.isEmpty() && !pastas.contains(videos))
            pastas << videos;
        auto *g = new Galeria(pastas, nullptr);
        // A Captura acabou de gravar: aparece na hora.
        QObject::connect(Capturas::instancia(), &Capturas::salva, g, &Galeria::atualizar);
        QObject::connect(Gravacao::instancia(), &Gravacao::salvo, g, &Galeria::atualizar);
        g->atualizar();
        return g;
    }();
    return unica;
}

Galeria *Galeria::create(QQmlEngine *, QJSEngine *)
{
    auto *g = instancia();
    QJSEngine::setObjectOwnership(g, QJSEngine::CppOwnership);
    return g;
}

bool Galeria::ehImagem(const QString &arquivo)
{
    static const QRegularExpression re(QStringLiteral("\\.(png|jpe?g|webp)$"), QRegularExpression::CaseInsensitiveOption);
    return re.match(arquivo).hasMatch();
}

bool Galeria::ehVideo(const QString &arquivo)
{
    static const QRegularExpression re(QStringLiteral("\\.(mp4|webm|mkv)$"), QRegularExpression::CaseInsensitiveOption);
    return re.match(arquivo).hasMatch();
}

QString Galeria::origemDoArquivo(const QString &arquivo)
{
    static const QRegularExpression re(QStringLiteral("^(.+)_\\d{4}-\\d{2}-\\d{2}_\\d{2}-\\d{2}-\\d{2}(-\\d{3})?\\.\\w+$"));
    const auto m = re.match(QFileInfo(arquivo).fileName());
    return m.hasMatch() ? m.captured(1) : QString();
}

void Galeria::atualizar()
{
    struct Item { QVariantMap mapa; QDateTime quando; };
    QList<Item> lista;
    QStringList vigiadas;
    const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    for (const QString &pasta : std::as_const(m_pastas)) {
        if (!QDir(pasta).exists())
            continue;
        vigiadas << pasta;
        // Só o primeiro nível: subpastas de Imagens são do usuário, não da Galeria.
        QDirIterator it(pasta, QDir::Files);
        while (it.hasNext()) {
            const QFileInfo f(it.next());
            const bool video = ehVideo(f.fileName());
            if (!video && !ehImagem(f.fileName()))
                continue;
            const QString origem = origemDoArquivo(f.fileName());
            QString nome = QStringLiteral("Lobby");
            // "Aspis_..." são capturas do nome antigo do projeto.
            if (!origem.isEmpty() && origem != QLatin1String("Lobby") && origem != QLatin1String("Aspis")) {
                const QString n = Biblioteca::instancia()->nome(origem);
                nome = n.isEmpty() ? origem : n;
            }
            const QDateTime quando = f.lastModified();
            lista.append({ { { QStringLiteral("caminho"), f.absoluteFilePath() },
                             { QStringLiteral("url"), QUrl::fromLocalFile(f.absoluteFilePath()).toString() },
                             { QStringLiteral("nome"), nome },
                             { QStringLiteral("origem"), origem.isEmpty() ? QStringLiteral("Lobby") : origem },
                             { QStringLiteral("data"), br.toString(quando, QStringLiteral("dd/MM/yyyy HH:mm")) },
                             { QStringLiteral("video"), video },
                             { QStringLiteral("miniatura"), video && QFileInfo::exists(Gravacao::miniatura(f.fileName()))
                                   ? QUrl::fromLocalFile(Gravacao::miniatura(f.fileName())).toString() : QString() } },
                           quando });
        }
    }
    std::sort(lista.begin(), lista.end(), [](const Item &a, const Item &b) { return a.quando > b.quando; });
    QVariantList itens;
    for (const Item &i : std::as_const(lista))
        itens << i.mapa;
    if (!m_vigia.directories().isEmpty())
        m_vigia.removePaths(m_vigia.directories());
    if (!vigiadas.isEmpty())
        m_vigia.addPaths(vigiadas);
    if (itens != m_itens) {
        m_itens = itens;
        emit itensChanged();
    }
}

bool Galeria::apagar(const QStringList &caminhos)
{
    bool tudo = true;
    for (const QString &c : caminhos) {
        // Só o que está na Galeria.
        bool conhecido = false;
        for (const QVariant &v : std::as_const(m_itens))
            conhecido = conhecido || v.toMap().value(QStringLiteral("caminho")).toString() == c;
        if (!conhecido || !(QFile::moveToTrash(c) || QFile::remove(c)))
            tudo = false;
        else if (ehVideo(c))
            QFile::remove(Gravacao::miniatura(c));
    }
    atualizar();
    return tudo;
}

QVariantMap Galeria::detalhes(const QString &caminho) const
{
    const QFileInfo f(caminho);
    QVariantMap d;
    d[QStringLiteral("arquivo")] = f.fileName();
    d[QStringLiteral("pasta")] = f.absolutePath();
    const QLocale br(QLocale::Portuguese, QLocale::Brazil);
    d[QStringLiteral("tamanho")] = br.formattedDataSize(f.size(), 1, QLocale::DataSizeTraditionalFormat);
    const QSize s = QImageReader(caminho).size();
    d[QStringLiteral("resolucao")] = s.isValid() ? QStringLiteral("%1 × %2").arg(s.width()).arg(s.height()) : QString();
    return d;
}
