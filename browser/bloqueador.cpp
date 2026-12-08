#include "bloqueador.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>
#include <QWebEngineUrlRequestInfo>

namespace {
struct Lista {
    const char *arquivo;
    const char *endereco;
};
constexpr Lista listas[] = {
    { "easylist.txt", "https://easylist.to/easylist/easylist.txt" },
    { "easylistportuguese.txt", "https://easylist-downloads.adblockplus.org/easylistportuguese.txt" },
    { "easyprivacy.txt", "https://easylist.to/easylist/easyprivacy.txt" },
};
constexpr qint64 validadeMs = 4LL * 24 * 3600 * 1000; // as listas pedem 4 dias
// Enquanto as listas não chegam (primeira vez sem rede): os maiores.
constexpr const char *dominiosBasicos[] = {
    "doubleclick.net", "googlesyndication.com", "googleadservices.com", "adservice.google.com",
    "googletagservices.com", "pagead2.googlesyndication.com", "adnxs.com", "criteo.com", "criteo.net",
    "taboola.com", "outbrain.com", "amazon-adsystem.com", "adsrvr.org", "pubmatic.com", "rubiconproject.com",
    "openx.net", "casalemedia.com", "moatads.com", "scorecardresearch.com", "smartadserver.com",
    "teads.tv", "yieldmo.com", "media.net", "popads.net", "propellerads.com", "adform.net",
};

QSettings configuracao()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch-browser"));
}

// "exemplo.com.br" para "a.b.exemplo.com.br": o bastante para saber se o
// pedido vem do mesmo site (sem a lista completa de sufixos públicos).
QString siteDe(const QString &host)
{
    const QStringList partes = host.split(u'.', Qt::SkipEmptyParts);
    if (partes.size() <= 2)
        return host;
    // Segundo nível curto (com.br, co.uk, gov.br...): pega três partes.
    const bool curto = partes.at(partes.size() - 2).size() <= 3 && partes.last().size() == 2;
    return partes.mid(partes.size() - (curto ? 3 : 2)).join(u'.');
}

bool contemSufixo(const QSet<QString> &conjunto, const QString &host)
{
    if (conjunto.isEmpty())
        return false;
    QStringView h(host);
    for (;;) {
        if (conjunto.contains(h.toString()))
            return true;
        const qsizetype ponto = h.indexOf(u'.');
        if (ponto < 0)
            return false;
        h = h.mid(ponto + 1);
    }
}

// Domínio de uma regra "||dominio^" (ou "||dominio^$opcoes"); vazio se a regra tiver caminho.
QString dominioDaRegra(QStringView corpo, QStringView &opcoes)
{
    const qsizetype cifrao = corpo.indexOf(u'$');
    opcoes = cifrao >= 0 ? corpo.mid(cifrao + 1) : QStringView();
    QStringView alvo = cifrao >= 0 ? corpo.left(cifrao) : corpo;
    if (!alvo.endsWith(u'^'))
        return {};
    alvo.chop(1);
    for (QChar c : alvo)
        if (!(c.isLetterOrNumber() || c == u'.' || c == u'-'))
            return {};
    return alvo.toString().toLower();
}
} // namespace

Bloqueador::Bloqueador(QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent)
{
    m_ativo = configuracao().value(QStringLiteral("navegador/bloquearAnuncios"), true).toBool();
    auto basicas = std::make_shared<Regras>();
    for (const char *d : dominiosBasicos)
        basicas->bloqueio.insert(QString::fromLatin1(d));
    m_regras = basicas;
    // Depois de abrir a janela: ler e compilar as listas não atrasa a página inicial.
    QTimer::singleShot(0, this, &Bloqueador::carregar);
}

Bloqueador::~Bloqueador() = default;

QString Bloqueador::pasta() const
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/lblaunch/navegador/listas");
}

void Bloqueador::setAtivo(bool a)
{
    if (m_ativo == a)
        return;
    m_ativo = a;
    configuracao().setValue(QStringLiteral("navegador/bloquearAnuncios"), a);
    emit ativoChanged();
}

int Bloqueador::regras() const
{
    return int(m_regras->bloqueio.size() + m_regras->terceiros.size() + m_regras->seletoresGerais.size());
}

QString Bloqueador::cssGeral() const
{
    return m_regras->css;
}

QString Bloqueador::cssDoSite(const QString &host) const
{
    QString css;
    QStringView h(host);
    for (;;) {
        for (const QString &s : m_regras->seletoresPorSite.value(h.toString()))
            css += s + QStringLiteral("{display:none!important}\n");
        const qsizetype ponto = h.indexOf(u'.');
        if (ponto < 0)
            break;
        h = h.mid(ponto + 1);
    }
    return css;
}

void Bloqueador::novaPagina()
{
    if (m_naPagina == 0)
        return;
    m_naPagina = 0;
    emit bloqueadosNaPaginaChanged();
}

void Bloqueador::lerLista(const QString &texto, Regras &r)
{
    for (QStringView linha : QStringView(texto).split(u'\n')) {
        linha = linha.trimmed();
        if (linha.isEmpty() || linha.startsWith(u'!') || linha.startsWith(u'['))
            continue;
        QStringView opcoes;
        if (linha.startsWith(u"@@||")) {
            const QString d = dominioDaRegra(linha.mid(4), opcoes);
            if (!d.isEmpty())
                r.excecoes.insert(d);
            continue;
        }
        if (linha.startsWith(u"||")) {
            const QString d = dominioDaRegra(linha.mid(2), opcoes);
            if (d.isEmpty())
                continue;
            if (opcoes.isEmpty())
                r.bloqueio.insert(d);
            else if (opcoes == u"third-party" || opcoes == u"3p")
                r.terceiros.insert(d);
            continue;
        }
        // Esconder elementos: "##seletor" ou "a.com,b.com##seletor" (sem
        // exceções "#@#", sintaxe estendida "#?#"/"#$#" nem "~site").
        const qsizetype marca = linha.indexOf(u"##");
        if (marca < 0)
            continue;
        const QStringView sites = linha.left(marca);
        const QString seletor = linha.mid(marca + 2).toString();
        if (seletor.isEmpty() || seletor.contains(QStringLiteral(":-abp-")) || seletor.contains(u'{')
            || sites.contains(u'#') || sites.contains(u'~'))
            continue;
        if (sites.isEmpty()) {
            r.seletoresGerais.append(seletor);
        } else {
            for (QStringView s : sites.split(u','))
                if (!s.isEmpty())
                    r.seletoresPorSite[s.toString().toLower()].append(seletor);
        }
    }
}

bool Bloqueador::bloquear(const Regras &r, const QString &host, const QString &hostDaPagina)
{
    if (host.isEmpty() || contemSufixo(r.excecoes, host))
        return false;
    if (contemSufixo(r.bloqueio, host))
        return true;
    return !hostDaPagina.isEmpty() && siteDe(host) != siteDe(hostDaPagina) && contemSufixo(r.terceiros, host);
}

void Bloqueador::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (!m_ativo)
        return;
    // A página que a pessoa abriu nunca é bloqueada, só o que vem dentro dela.
    if (info.resourceType() == QWebEngineUrlRequestInfo::ResourceTypeMainFrame)
        return;
    const QUrl url = info.requestUrl();
    if (url.scheme() != QLatin1String("http") && url.scheme() != QLatin1String("https")
        && url.scheme() != QLatin1String("ws") && url.scheme() != QLatin1String("wss"))
        return;
    if (bloquear(*m_regras, url.host().toLower(), info.firstPartyUrl().host().toLower())) {
        info.block(true);
        ++m_naPagina;
        emit bloqueadosNaPaginaChanged();
    }
}

void Bloqueador::carregar()
{
    // Lê e compila numa thread à parte; troca as regras de uma vez no fim.
    QStringList arquivos;
    for (const Lista &l : listas)
        arquivos << pasta() + u'/' + QString::fromLatin1(l.arquivo);
    auto *trabalho = QThread::create([this, arquivos] {
        auto r = std::make_shared<Regras>();
        for (const char *d : dominiosBasicos)
            r->bloqueio.insert(QString::fromLatin1(d));
        for (const QString &caminho : arquivos) {
            QFile f(caminho);
            if (f.open(QIODevice::ReadOnly))
                lerLista(QString::fromUtf8(f.readAll()), *r);
        }
        // Uma regra CSS por seletor: um seletor inválido não derruba os outros.
        QString css;
        css.reserve(r->seletoresGerais.size() * 48);
        for (const QString &s : std::as_const(r->seletoresGerais))
            css += s + QStringLiteral("{display:none!important}\n");
        r->css = css;
        std::shared_ptr<const Regras> pronto = r;
        QMetaObject::invokeMethod(this, [this, pronto] {
            m_regras = pronto;
            emit regrasChanged();
        }, Qt::QueuedConnection);
    });
    connect(trabalho, &QThread::finished, trabalho, &QObject::deleteLater);
    // Na primeira leitura, confere se as listas venceram (depois, a cada 6 h).
    if (!m_verificou) {
        m_verificou = true;
        connect(trabalho, &QThread::finished, this, &Bloqueador::baixarSeVencidas);
        auto *periodico = new QTimer(this);
        connect(periodico, &QTimer::timeout, this, &Bloqueador::baixarSeVencidas);
        periodico->start(6 * 3600 * 1000);
    }
    trabalho->start(QThread::LowPriority);
}

void Bloqueador::baixarSeVencidas()
{
    if (m_baixando > 0)
        return;
    QDir().mkpath(pasta());
    m_baixouAlguma = false;
    const qint64 agora = QDateTime::currentMSecsSinceEpoch();
    for (const Lista &l : listas) {
        const QString caminho = pasta() + u'/' + QString::fromLatin1(l.arquivo);
        const QFileInfo info(caminho);
        if (info.exists() && agora - info.lastModified().toMSecsSinceEpoch() < validadeMs)
            continue;
        if (!m_rede)
            m_rede = new QNetworkAccessManager(this);
        QNetworkRequest pedido{ QUrl(QString::fromLatin1(l.endereco)) };
        pedido.setTransferTimeout(60000);
        QNetworkReply *resposta = m_rede->get(pedido);
        ++m_baixando;
        connect(resposta, &QNetworkReply::finished, this, [this, resposta, caminho] {
            resposta->deleteLater();
            const QByteArray dados = resposta->readAll();
            // Só troca o arquivo se veio uma lista de verdade.
            if (resposta->error() == QNetworkReply::NoError && dados.startsWith("[Adblock")) {
                QSaveFile f(caminho);
                if (f.open(QIODevice::WriteOnly)) {
                    f.write(dados);
                    if (f.commit())
                        m_baixouAlguma = true;
                }
            }
            if (--m_baixando == 0 && (m_baixouAlguma || resposta->error() == QNetworkReply::NoError))
                carregar(); // recompila com as listas novas
        });
    }
}
