#include "biblioteca.h"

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

// Desfaz os escapes de valor do .desktop (\s \n \t \\).
QString desescapar(const QString &v)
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

Biblioteca::Biblioteca(const QStringList &pastasDeDados, QObject *parent)
    : QObject(parent)
    , m_pastas(pastasDeDados)
{
    // Instalou ou removeu um jogo: relê (com um respiro para o instalador terminar).
    auto *atraso = new QTimer(this);
    atraso->setSingleShot(true);
    atraso->setInterval(1500);
    connect(atraso, &QTimer::timeout, this, &Biblioteca::atualizar);
    connect(&m_vigia, &QFileSystemWatcher::directoryChanged, atraso, qOverload<>(&QTimer::start));
    atualizar();
}

Biblioteca *Biblioteca::instancia()
{
    static Biblioteca *unica = new Biblioteca(pastasPadrao(), nullptr);
    return unica;
}

Biblioteca *Biblioteca::create(QQmlEngine *, QJSEngine *)
{
    auto *b = instancia();
    QJSEngine::setObjectOwnership(b, QJSEngine::CppOwnership);
    return b;
}

QStringList Biblioteca::pastasPadrao()
{
    QStringList pastas;
    const QString casa = qEnvironmentVariable("XDG_DATA_HOME", QDir::homePath() + QStringLiteral("/.local/share"));
    pastas << casa << casa + QStringLiteral("/flatpak/exports/share") << QStringLiteral("/var/lib/flatpak/exports/share");
    const QString dirs = qEnvironmentVariable("XDG_DATA_DIRS", QStringLiteral("/usr/local/share:/usr/share"));
    for (const QString &d : dirs.split(QLatin1Char(':'), Qt::SkipEmptyParts))
        if (!pastas.contains(d))
            pastas << d;
    return pastas;
}

QStringList Biblioteca::limparComando(const QString &exec)
{
    QStringList partes = QProcess::splitCommand(exec);
    QStringList r;
    for (QString p : partes) {
        // Códigos de campo sozinhos somem; dentro de um argumento, também.
        static const QStringList codigos = { QStringLiteral("%f"), QStringLiteral("%F"), QStringLiteral("%u"), QStringLiteral("%U"),
                                             QStringLiteral("%i"), QStringLiteral("%c"), QStringLiteral("%k"), QStringLiteral("%d"),
                                             QStringLiteral("%D"), QStringLiteral("%n"), QStringLiteral("%N"), QStringLiteral("%v"),
                                             QStringLiteral("%m") };
        if (codigos.contains(p))
            continue;
        for (const QString &c : codigos)
            p.remove(c);
        p.replace(QStringLiteral("%%"), QStringLiteral("%"));
        r << p;
    }
    return r;
}

EntradaDesktop Biblioteca::lerDesktop(const QByteArray &conteudo, const QString &id)
{
    EntradaDesktop e;
    e.id = id;
    QHash<QString, QString> chaves;
    bool naSecao = false;
    for (const QByteArray &bruta : conteudo.split('\n')) {
        const QString linha = QString::fromUtf8(bruta).trimmed();
        if (linha.isEmpty() || linha.startsWith(QLatin1Char('#')))
            continue;
        if (linha.startsWith(QLatin1Char('['))) {
            naSecao = linha == QLatin1String("[Desktop Entry]");
            continue;
        }
        const int igual = linha.indexOf(QLatin1Char('='));
        if (!naSecao || igual <= 0)
            continue;
        chaves.insert(linha.left(igual).trimmed(), linha.mid(igual + 1).trimmed());
    }
    // Nome no idioma da interface (pt_BR, depois pt).
    e.nome = desescapar(chaves.value(QStringLiteral("Name[pt_BR]"), chaves.value(QStringLiteral("Name[pt]"), chaves.value(QStringLiteral("Name")))));
    e.comando = limparComando(chaves.value(QStringLiteral("Exec")));
    e.icone = desescapar(chaves.value(QStringLiteral("Icon")));
    e.categorias = chaves.value(QStringLiteral("Categories")).split(QLatin1Char(';'), Qt::SkipEmptyParts);
    const auto sim = [&](const char *k) { return chaves.value(QString::fromLatin1(k)).compare(QLatin1String("true"), Qt::CaseInsensitive) == 0; };
    bool ok = chaves.value(QStringLiteral("Type")) == QLatin1String("Application") && !sim("NoDisplay") && !sim("Hidden")
              && !sim("Terminal") && !e.comando.isEmpty() && !e.nome.isEmpty();
    const QString tryExec = chaves.value(QStringLiteral("TryExec"));
    if (ok && !tryExec.isEmpty())
        ok = QFileInfo(tryExec).isAbsolute() ? QFileInfo(tryExec).isExecutable() : !QStandardPaths::findExecutable(tryExec).isEmpty();
    e.valida = ok;
    return e;
}

bool Biblioteca::ehJogo(const EntradaDesktop &e)
{
    return e.valida && (e.categorias.contains(QLatin1String("Game")) || e.categorias.contains(QLatin1String("Emulator")));
}

QString Biblioteca::acharIcone(const QString &nome) const
{
    if (nome.isEmpty())
        return {};
    if (QFileInfo(nome).isAbsolute())
        return QFileInfo::exists(nome) ? nome : QString();
    static const QStringList tamanhos = { QStringLiteral("256x256"), QStringLiteral("512x512"), QStringLiteral("scalable"),
                                          QStringLiteral("192x192"), QStringLiteral("128x128"), QStringLiteral("96x96"),
                                          QStringLiteral("64x64"), QStringLiteral("48x48") };
    static const QStringList extensoes = { QStringLiteral(".png"), QStringLiteral(".svg") };
    for (const QString &tam : tamanhos)
        for (const QString &pasta : m_pastas)
            for (const QString &ext : extensoes) {
                const QString c = pasta + QStringLiteral("/icons/hicolor/") + tam + QStringLiteral("/apps/") + nome + ext;
                if (QFileInfo::exists(c))
                    return c;
            }
    for (const QString &ext : { QStringLiteral(".png"), QStringLiteral(".svg"), QStringLiteral(".xpm") }) {
        const QString c = QStringLiteral("/usr/share/pixmaps/") + nome + ext;
        if (QFileInfo::exists(c))
            return c;
    }
    return {};
}

QString Biblioteca::corDoIcone(const QString &arquivo)
{
    if (arquivo.isEmpty())
        return QStringLiteral("#3A3A40");
    if (m_cores.contains(arquivo))
        return m_cores.value(arquivo);
    // Média das cores visíveis do ícone, escurecida para o fundo do tile.
    QImageReader leitor(arquivo);
    leitor.setScaledSize(QSize(32, 32));
    const QImage img = leitor.read().convertToFormat(QImage::Format_ARGB32);
    double r = 0, g = 0, b = 0, peso = 0;
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x) {
            const QColor c = QColor::fromRgba(img.pixel(x, y));
            const double a = c.alphaF() * (0.2 + c.hsvSaturationF()); // cores vivas pesam mais
            r += c.redF() * a;
            g += c.greenF() * a;
            b += c.blueF() * a;
            peso += a;
        }
    QColor cor = peso > 0 ? QColor::fromRgbF(r / peso, g / peso, b / peso) : QColor(0x3A, 0x3A, 0x40);
    float h, s, v;
    cor.getHsvF(&h, &s, &v);
    cor = QColor::fromHsvF(h < 0 ? 0 : h, qMin(s, 0.75f), qBound(0.25f, v * 0.7f, 0.55f));
    const QString nome = cor.name();
    m_cores.insert(arquivo, nome);
    return nome;
}

void Biblioteca::atualizar()
{
    // O primeiro com o mesmo id vence (pasta pessoal antes do sistema).
    m_entradas.clear();
    QStringList vigiadas;
    for (const QString &pasta : std::as_const(m_pastas)) {
        const QString apps = pasta + QStringLiteral("/applications");
        if (!QDir(apps).exists())
            continue;
        vigiadas << apps;
        QDirIterator it(apps, { QStringLiteral("*.desktop") }, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QString caminho = it.next();
            // Id do padrão: caminho relativo com / trocado por -.
            QString id = QDir(apps).relativeFilePath(caminho);
            id.chop(8);
            id.replace(QLatin1Char('/'), QLatin1Char('-'));
            if (m_entradas.contains(id))
                continue;
            QFile f(caminho);
            if (!f.open(QIODevice::ReadOnly))
                continue;
            EntradaDesktop e = lerDesktop(f.readAll(), id);
            e.arquivo = caminho;
            m_entradas.insert(id, e);
        }
    }
    if (!m_vigia.directories().isEmpty())
        m_vigia.removePaths(m_vigia.directories());
    if (!vigiadas.isEmpty())
        m_vigia.addPaths(vigiadas);

    struct Item { QVariantMap mapa; qint64 uso; };
    QList<Item> itens;
    QSettings &cfg = config();
    for (const EntradaDesktop &e : std::as_const(m_entradas)) {
        if (!ehJogo(e))
            continue;
        const QString icone = acharIcone(e.icone);
        itens.append({ { { QStringLiteral("id"), e.id },
                         { QStringLiteral("nome"), e.nome },
                         { QStringLiteral("icone"), icone.isEmpty() ? QString() : QUrl::fromLocalFile(icone).toString() },
                         { QStringLiteral("cor"), corDoIcone(icone) } },
                       cfg.value(QStringLiteral("biblioteca/uso/") + e.id, 0).toLongLong() });
    }
    std::sort(itens.begin(), itens.end(), [](const Item &a, const Item &b) {
        if (a.uso != b.uso)
            return a.uso > b.uso;
        return QString::localeAwareCompare(a.mapa.value(QStringLiteral("nome")).toString(), b.mapa.value(QStringLiteral("nome")).toString()) < 0;
    });
    QVariantList lista;
    for (const Item &i : itens)
        lista.append(i.mapa);
    if (lista != m_jogos) {
        m_jogos = lista;
        emit jogosChanged();
    }
}

QStringList Biblioteca::comando(const QString &id) const
{
    return m_entradas.value(id).comando;
}

QString Biblioteca::nome(const QString &id) const
{
    return m_entradas.value(id).nome;
}

void Biblioteca::marcarUso(const QString &id)
{
    config().setValue(QStringLiteral("biblioteca/uso/") + id, QDateTime::currentSecsSinceEpoch());
    config().sync();
    atualizar();
}

// --- Opções do software ------------------------------------------------------

namespace {
QString rodar(const QString &programa, const QStringList &args, int ms = 3000)
{
    QProcess p;
    p.start(programa, args);
    if (!p.waitForFinished(ms) || p.exitStatus() != QProcess::NormalExit)
        return QString();
    return QString::fromUtf8(p.readAllStandardOutput());
}
}

QString Biblioteca::pastaDeDados(const QString &id, const QStringList &comando, const QString &home)
{
    QStringList nomes { id };
    if (!comando.isEmpty())
        nomes << QFileInfo(comando.first()).fileName();
    for (const QString &n : std::as_const(nomes)) {
        if (n.isEmpty())
            continue;
        for (const QString &base : { home + QStringLiteral("/.local/share/"), home + QStringLiteral("/.config/"), home + QStringLiteral("/.") }) {
            if (QFileInfo(base + n).isDir())
                return base + n;
        }
    }
    return QString();
}

QPair<QString, QString> Biblioteca::lerPolicy(const QString &saida)
{
    // "  Instalado: 0.6.3-3" / "  Installed: ..." e "  Candidato: ..." / "  Candidate: ..."
    QString instalada, candidata;
    for (const QString &linha : saida.split(QLatin1Char('\n'))) {
        const QString l = linha.trimmed();
        const int doisPontos = l.indexOf(QLatin1Char(':'));
        if (doisPontos < 0)
            continue;
        const QString chave = l.left(doisPontos), valor = l.mid(doisPontos + 1).trimmed();
        if (instalada.isEmpty() && (chave == QLatin1String("Instalado") || chave == QLatin1String("Installed")))
            instalada = valor;
        else if (candidata.isEmpty() && (chave == QLatin1String("Candidato") || chave == QLatin1String("Candidate")))
            candidata = valor;
    }
    return { instalada, candidata };
}

void Biblioteca::carregarDetalhes(const QString &id)
{
    const EntradaDesktop e = m_entradas.value(id);
    QThreadPool::globalInstance()->start([this, e]() {
        QVariantMap d;
        d[QStringLiteral("comando")] = e.comando.join(QLatin1Char(' '));
        d[QStringLiteral("arquivo")] = e.arquivo;
        QString origem = QStringLiteral("Atalho do sistema");
        QString pacote, versao, candidata;
        if (e.arquivo.contains(QLatin1String("/flatpak/"))) {
            origem = QStringLiteral("Flatpak");
        } else if (e.comando.value(0) == QLatin1String("steam") || e.comando.join(QLatin1Char(' ')).contains(QLatin1String("steam://"))) {
            origem = QStringLiteral("Steam");
        } else {
            // Pacote Debian dono do programa (ou do .desktop).
            QString alvo = QStandardPaths::findExecutable(e.comando.value(0));
            if (!alvo.isEmpty())
                alvo = QFileInfo(alvo).canonicalFilePath();
            for (const QString &arq : { alvo, e.arquivo }) {
                if (arq.isEmpty())
                    continue;
                const QString saida = rodar(QStringLiteral("dpkg"), { QStringLiteral("-S"), arq });
                const int doisPontos = saida.indexOf(QLatin1Char(':'));
                if (doisPontos > 0) {
                    pacote = saida.left(doisPontos).split(QLatin1Char(',')).first().trimmed();
                    break;
                }
            }
            if (!pacote.isEmpty()) {
                origem = QStringLiteral("Pacote Debian");
                const auto [inst, cand] = lerPolicy(rodar(QStringLiteral("apt-cache"), { QStringLiteral("policy"), pacote }, 5000));
                versao = inst;
                candidata = cand;
            }
        }
        d[QStringLiteral("origem")] = origem;
        d[QStringLiteral("pacote")] = pacote;
        d[QStringLiteral("versao")] = versao;
        d[QStringLiteral("candidata")] = candidata;
        d[QStringLiteral("pastaDados")] = pastaDeDados(e.id, e.comando, QDir::homePath());
        const QString id = e.id;
        QMetaObject::invokeMethod(this, [this, id, d]() { emit detalhesProntos(id, d); }, Qt::QueuedConnection);
    });
}

void Biblioteca::desinstalar(const QString &id, const QString &pacote)
{
    if (pacote.isEmpty()) {
        emit desinstalacaoConcluida(id, false, QStringLiteral("Este software não veio de um pacote do sistema e não pode ser apagado por aqui."));
        return;
    }
    auto *p = new QProcess(this);
    // pkexec usa o agente do polkit do próprio shell (o cartão de senha).
    p->start(QStringLiteral("pkexec"), { QStringLiteral("/usr/bin/apt-get"), QStringLiteral("remove"), QStringLiteral("-y"), pacote });
    connect(p, &QProcess::finished, this, [this, p, id](int codigo, QProcess::ExitStatus status) {
        p->deleteLater();
        const bool ok = status == QProcess::NormalExit && codigo == 0;
        // 126/127: senha cancelada ou negada.
        emit desinstalacaoConcluida(id, ok, ok ? QStringLiteral("O software foi apagado. Os dados salvos foram mantidos.")
                                               : codigo == 126 || codigo == 127 ? QString()
                                                                                : QStringLiteral("Não foi possível apagar o software."));
        if (ok)
            atualizar();
    });
    connect(p, &QProcess::errorOccurred, this, [this, p, id](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) {
            p->deleteLater();
            emit desinstalacaoConcluida(id, false, QStringLiteral("Não foi possível apagar o software (pkexec não encontrado)."));
        }
    });
}

bool Biblioteca::gamescopeInstalado() const
{
    return !QStandardPaths::findExecutable(QStringLiteral("gamescope")).isEmpty();
}

bool Biblioteca::usaGamescope(const QString &id) const
{
    return gamescopeInstalado() && config().value(QStringLiteral("biblioteca/gamescope/") + id, false).toBool();
}

void Biblioteca::definirGamescope(const QString &id, bool usar)
{
    config().setValue(QStringLiteral("biblioteca/gamescope/") + id, usar);
}

// --- Histórico de jogo --------------------------------------------------------

void Biblioteca::registrarTempo(const QString &id, qint64 segundos)
{
    if (id.isEmpty() || segundos <= 0)
        return;
    const QString chave = QStringLiteral("biblioteca/tempo/") + id;
    config().setValue(chave, config().value(chave, 0).toLongLong() + segundos);
    ++m_revisaoHistorico;
    emit historicoChanged();
}

QVariantList Biblioteca::historico(int) const
{
    QSettings &cfg = config();
    QVariantList lista;
    // m_jogos já vem do último usado para o primeiro.
    for (const QVariant &v : m_jogos) {
        QVariantMap j = v.toMap();
        const qint64 s = cfg.value(QStringLiteral("biblioteca/tempo/") + j.value(QStringLiteral("id")).toString(), 0).toLongLong();
        if (s <= 0)
            continue;
        j[QStringLiteral("segundos")] = s;
        lista << j;
    }
    return lista;
}

void Biblioteca::apagarHistorico()
{
    config().remove(QStringLiteral("biblioteca/tempo"));
    ++m_revisaoHistorico;
    emit historicoChanged();
}
