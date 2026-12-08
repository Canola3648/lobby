#include "configuracoes.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJSEngine>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSettings>

Configuracoes::Configuracoes(QObject *parent)
    : QObject(parent)
    , m_config(new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch")))
{
    m_padroes = {
        { QStringLiteral("tema"), QStringLiteral("escuro") },
        { QStringLiteral("aviao"), false },
        { QStringLiteral("bloqueio/noRepouso"), true },
        { QStringLiteral("repouso/automatico"), 10 },
        { QStringLiteral("repouso/duranteConteudo"), false },
        { QStringLiteral("repouso/carregador"), true },
        { QStringLiteral("brilho/software"), 100 },
        { QStringLiteral("notificacoes/downloads"), true },
        { QStringLiteral("notificacoes/amigos"), true },
        { QStringLiteral("notificacoes/online"), true },
        { QStringLiteral("notificacoes/som"), true },
        { QStringLiteral("perfil/historicoVisivel"), QStringLiteral("Amigos") },
        { QStringLiteral("perfil/onlineVisivel"), QStringLiteral("Todos os amigos") },
        { QStringLiteral("perfil/notifSolicitacoes"), true },
        { QStringLiteral("perfil/notifOnline"), true },
        { QStringLiteral("perfil/notifConvites"), true },
        { QStringLiteral("perfil/notifVoz"), true },
        { QStringLiteral("perfil/receberSolicitacoes"), true },
        { QStringLiteral("controles/vibracao"), true },
        { QStringLiteral("controles/layout"), 0 },
        { QStringLiteral("sistema/bateriaPorcentagem"), true },
        { QStringLiteral("captura/gravarVideo"), true },
    };
}

Configuracoes::~Configuracoes()
{
    delete m_config;
}

Configuracoes *Configuracoes::instancia()
{
    static Configuracoes *unica = new Configuracoes(nullptr);
    return unica;
}

Configuracoes *Configuracoes::create(QQmlEngine *, QJSEngine *)
{
    auto *c = instancia();
    QJSEngine::setObjectOwnership(c, QJSEngine::CppOwnership);
    return c;
}

QVariant Configuracoes::valor(const QString &chave, int) const
{
    const QVariant p = m_padroes.value(chave);
    QVariant v = m_config->value(QStringLiteral("preferencias/") + chave, p);
    if (p.isValid() && v.metaType() != p.metaType() && !v.convert(p.metaType()))
        return p;
    return v;
}

void Configuracoes::definir(const QString &chave, const QVariant &novo)
{
    if (valor(chave) == novo)
        return;
    m_config->setValue(QStringLiteral("preferencias/") + chave, novo);
    m_config->sync();
    ++m_revisao;
    emit mudou(chave);
}

void Configuracoes::restaurarPadroes()
{
    m_config->remove(QStringLiteral("preferencias"));
    m_config->sync();
    ++m_revisao;
    emit mudou(QString());
}

QString Configuracoes::versao() const
{
#ifdef LBLAUNCH_VERSAO
    return QStringLiteral(LBLAUNCH_VERSAO);
#else
    return QStringLiteral("desenvolvimento");
#endif
}

QStringList Configuracoes::historicoDeErros(int maximo) const
{
    // Registro gravado pela entrada automática (/etc/profile.d/lblaunch.sh).
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericStateLocation);
    QFile f(QDir(base.isEmpty() ? QDir::homePath() + QStringLiteral("/.local/state") : base)
                .filePath(QStringLiteral("lblaunch/sessao.log")));
    QStringList linhas;
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return linhas;
    static const QRegularExpression problema(QStringLiteral("(warning|critical|fatal|error|erro|falh)"),
                                             QRegularExpression::CaseInsensitiveOption);
    while (!f.atEnd()) {
        const QString l = QString::fromUtf8(f.readLine()).trimmed();
        if (!l.isEmpty() && problema.match(l).hasMatch())
            linhas.prepend(l);
    }
    return linhas.mid(0, maximo);
}

bool Configuracoes::existe(const QString &caminho) const
{
    const QDir d(caminho);
    return d.exists() ? !d.isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot) : QFileInfo::exists(caminho);
}
