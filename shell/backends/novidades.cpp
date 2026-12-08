#include "novidades.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTextDocumentFragment>
#include <QXmlStreamReader>
#include <algorithm>

namespace {
constexpr qint64 intervaloFeedS = 3600;
constexpr int maximoPorCanal = 30;

QDateTime lerData(const QString &texto)
{
    const QString t = texto.trimmed();
    QDateTime d = QDateTime::fromString(t, Qt::RFC2822Date);
    if (!d.isValid())
        d = QDateTime::fromString(t, Qt::ISODate);
    if (!d.isValid())
        d = QDateTime::fromString(t, Qt::ISODateWithMs);
    if (!d.isValid())
        d = QDateTime(QDate::fromString(t.left(10), Qt::ISODate), QTime(12, 0));
    return d;
}
} // namespace

Novidades::Novidades(const QString &arquivoCanais, const QString &pastaCache, QObject *parent)
    : QObject(parent)
    , m_pastaCache(pastaCache)
    , m_config(new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch"), this))
{
    QFile f(arquivoCanais);
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonArray lista = QJsonDocument::fromJson(f.readAll()).object().value(QStringLiteral("canais")).toArray();
    for (const QJsonValue &v : lista) {
        const QJsonObject o = v.toObject();
        Canal c;
        c.id = o.value(QStringLiteral("id")).toString();
        c.nome = o.value(QStringLiteral("nome")).toString();
        c.publicador = o.value(QStringLiteral("publicador")).toString();
        c.inicial = o.value(QStringLiteral("inicial")).toString(c.nome.left(1).toUpper());
        c.cor = o.value(QStringLiteral("cor")).toString();
        c.tinta = o.value(QStringLiteral("tinta")).toString(QStringLiteral("#FFFFFF"));
        c.feed = o.value(QStringLiteral("feed")).toString();
        c.seguindoPadrao = o.value(QStringLiteral("seguindo")).toBool();
        for (const QJsonValue &iv : o.value(QStringLiteral("itens")).toArray()) {
            const QJsonObject io = iv.toObject();
            c.itens << Item{ io.value(QStringLiteral("titulo")).toString(), io.value(QStringLiteral("texto")).toString(),
                             io.value(QStringLiteral("link")).toString(), io.value(QStringLiteral("arte")).toString(),
                             io.value(QStringLiteral("cor")).toString(), lerData(io.value(QStringLiteral("data")).toString()) };
        }
        // Feed guardado da última vez.
        if (!c.feed.isEmpty()) {
            QFile cache(arquivoCache(c.id));
            if (cache.open(QIODevice::ReadOnly)) {
                c.itens = lerFeed(cache.readAll());
                c.baixadoEm = QFileInfo(cache).lastModified();
            }
        }
        if (!c.id.isEmpty())
            m_canais << c;
    }
}

Novidades *Novidades::instancia()
{
    static Novidades *unica = new Novidades(QStringLiteral(":/lblaunch/novidades/canais.json"),
                                            QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
                                                + QStringLiteral("/lblaunch/novidades"),
                                            nullptr);
    return unica;
}

Novidades *Novidades::create(QQmlEngine *, QJSEngine *)
{
    auto *n = instancia();
    QJSEngine::setObjectOwnership(n, QJSEngine::CppOwnership);
    return n;
}

QString Novidades::arquivoCache(const QString &id) const
{
    return m_pastaCache + QLatin1Char('/') + id + QStringLiteral(".xml");
}

bool Novidades::seguindo(const Canal &c) const
{
    return m_config->value(QStringLiteral("novidades/seguindo/") + c.id, c.seguindoPadrao).toBool();
}

QDateTime Novidades::ultimaData(const Canal &c) const
{
    QDateTime d;
    for (const Item &i : c.itens)
        if (!d.isValid() || i.data > d)
            d = i.data;
    return d;
}

QVariantList Novidades::canais() const
{
    const QDateTime visto = m_config->value(QStringLiteral("novidades/vistoEm")).toDateTime();
    QVariantList lista;
    for (const Canal &c : m_canais) {
        const QDateTime ultima = ultimaData(c);
        lista << QVariantMap{
            { QStringLiteral("id"), c.id },
            { QStringLiteral("nome"), c.nome },
            { QStringLiteral("publicador"), c.publicador },
            { QStringLiteral("cor"), c.cor },
            { QStringLiteral("tinta"), c.tinta },
            { QStringLiteral("inicial"), c.inicial },
            { QStringLiteral("seguindo"), seguindo(c) },
            { QStringLiteral("novo"), ultima.isValid() && (!visto.isValid() || ultima > visto) },
            { QStringLiteral("temFeed"), !c.feed.isEmpty() },
        };
    }
    return lista;
}

bool Novidades::temNovidade() const
{
    const QDateTime visto = m_config->value(QStringLiteral("novidades/vistoEm")).toDateTime();
    for (const Canal &c : m_canais) {
        const QDateTime ultima = ultimaData(c);
        if (seguindo(c) && ultima.isValid() && (!visto.isValid() || ultima > visto))
            return true;
    }
    return false;
}

QVariantList Novidades::itens() const
{
    struct Par { const Canal *canal; const Item *item; };
    QList<Par> todos;
    for (const Canal &c : m_canais)
        if (seguindo(c))
            for (const Item &i : c.itens)
                todos << Par{ &c, &i };
    std::stable_sort(todos.begin(), todos.end(), [](const Par &a, const Par &b) { return a.item->data > b.item->data; });
    QVariantList lista;
    for (const Par &p : std::as_const(todos)) {
        const Canal &c = *p.canal;
        const Item &i = *p.item;
        lista << QVariantMap{
            { QStringLiteral("canal"), c.id },
            { QStringLiteral("nomeCanal"), c.nome },
            { QStringLiteral("corCanal"), c.cor },
            { QStringLiteral("tintaCanal"), c.tinta },
            { QStringLiteral("inicial"), c.inicial },
            { QStringLiteral("titulo"), i.titulo },
            { QStringLiteral("texto"), i.texto },
            { QStringLiteral("link"), i.link },
            { QStringLiteral("arte"), i.arte.isEmpty() ? c.nome : i.arte },
            { QStringLiteral("cor"), i.cor.isEmpty() ? c.cor : i.cor },
            { QStringLiteral("data"), i.data },
            { QStringLiteral("dataTexto"), i.data.isValid() ? i.data.toLocalTime().toString(QStringLiteral("dd/MM/yyyy")) : QString() },
        };
    }
    return lista;
}

void Novidades::atualizar(bool forcar)
{
    if (qEnvironmentVariableIsSet("LBLAUNCH_NOVIDADES_SEM_REDE"))
        return;
    const QDateTime agora = QDateTime::currentDateTime();
    for (Canal &c : m_canais) {
        if (c.feed.isEmpty() || !seguindo(c))
            continue;
        if (!forcar && c.baixadoEm.isValid() && c.baixadoEm.secsTo(agora) < intervaloFeedS)
            continue;
        baixar(c);
    }
}

void Novidades::baixar(Canal &c)
{
    if (!m_rede) {
        m_rede = new QNetworkAccessManager(this);
        m_rede->setTransferTimeout(15000);
    }
    QNetworkRequest pedido{ QUrl(c.feed) };
    pedido.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Lobby"));
    pedido.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *resposta = m_rede->get(pedido);
    ++m_pendentes;
    emit carregandoChanged();
    const QString id = c.id;
    connect(resposta, &QNetworkReply::finished, this, [this, resposta, id] {
        resposta->deleteLater();
        --m_pendentes;
        emit carregandoChanged();
        if (resposta->error() != QNetworkReply::NoError)
            return;
        const QByteArray xml = resposta->readAll();
        const QList<Item> lidos = lerFeed(xml);
        if (lidos.isEmpty())
            return;
        for (Canal &c : m_canais) {
            if (c.id != id)
                continue;
            c.itens = lidos;
            c.baixadoEm = QDateTime::currentDateTime();
        }
        QDir().mkpath(m_pastaCache);
        QFile cache(arquivoCache(id));
        if (cache.open(QIODevice::WriteOnly))
            cache.write(xml);
        emit mudou();
    });
}

void Novidades::seguir(const QString &id, bool valor)
{
    m_config->setValue(QStringLiteral("novidades/seguindo/") + id, valor);
    emit mudou();
    if (valor)
        atualizar();
}

void Novidades::marcarVisto()
{
    m_config->setValue(QStringLiteral("novidades/vistoEm"), QDateTime::currentDateTime());
    emit mudou();
}

QString Novidades::textoLimpo(const QString &html)
{
    QString t = html;
    // Parágrafos e quebras viram linhas antes de tirar as tags.
    t.replace(QRegularExpression(QStringLiteral("<\\s*(br|/p|/li|/h\\d)\\s*/?>"), QRegularExpression::CaseInsensitiveOption), QStringLiteral("\n"));
    t = QTextDocumentFragment::fromHtml(t).toPlainText();
    t.replace(QChar::Nbsp, QLatin1Char(' '));
    t.replace(QRegularExpression(QStringLiteral("[ \\t]+")), QStringLiteral(" "));
    t.replace(QRegularExpression(QStringLiteral(" *\\n *")), QStringLiteral("\n"));
    t.replace(QRegularExpression(QStringLiteral("\\n{3,}")), QStringLiteral("\n\n"));
    return t.trimmed();
}

QList<Novidades::Item> Novidades::lerFeed(const QByteArray &xml)
{
    QList<Item> itens;
    QXmlStreamReader r(xml);
    Item atual;
    bool dentro = false;
    while (!r.atEnd()) {
        r.readNext();
        const QStringView nome = r.name();
        if (r.isStartElement()) {
            if (nome == u"item" || nome == u"entry") {
                atual = Item();
                dentro = true;
                continue;
            }
            if (!dentro)
                continue;
            if (nome == u"title") {
                atual.titulo = textoLimpo(r.readElementText(QXmlStreamReader::IncludeChildElements));
            } else if (nome == u"link") {
                const QString href = r.attributes().value(QStringLiteral("href")).toString();
                const QString rel = r.attributes().value(QStringLiteral("rel")).toString();
                const QString texto = r.readElementText().trimmed();
                if (atual.link.isEmpty() || rel == u"alternate")
                    atual.link = href.isEmpty() ? texto : href;
            } else if (nome == u"description" || nome == u"summary" || nome == u"content" || nome == u"encoded") {
                const QString texto = textoLimpo(r.readElementText(QXmlStreamReader::IncludeChildElements));
                // Fica o mais completo (content:encoded costuma ter o texto inteiro).
                if (texto.size() > atual.texto.size())
                    atual.texto = texto;
            } else if (nome == u"pubDate" || nome == u"date" || nome == u"updated" || nome == u"published") {
                const QDateTime d = lerData(r.readElementText());
                if (d.isValid() && (!atual.data.isValid() || nome != u"updated"))
                    atual.data = d;
            }
        } else if (r.isEndElement() && (nome == u"item" || nome == u"entry")) {
            dentro = false;
            if (!atual.titulo.isEmpty())
                itens << atual;
            if (itens.size() >= maximoPorCanal)
                break;
        }
    }
    return itens;
}
