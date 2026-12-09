#include "usuario.h"

#include <QJSEngine>
#include <QRandomGenerator>
#include <QSettings>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>
#include <vector>

namespace {
const QColor corPadrao(0xE0, 0x68, 0x3A);
}

Usuario::Usuario(QObject *parent)
    : QObject(parent)
    , m_config(new QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch")))
{
    if (const passwd *pw = getpwuid(getuid())) {
        m_login = QString::fromLocal8Bit(pw->pw_name);
        // Nome = primeiro campo do GECOS (nome completo); sem ele, o login.
        const QString gecos = QString::fromLocal8Bit(pw->pw_gecos).section(QLatin1Char(','), 0, 0).trimmed();
        m_nomeDoSistema = gecos.isEmpty() ? m_login : gecos;
    }
    if (m_nomeDoSistema.isEmpty())
        m_nomeDoSistema = QStringLiteral("Jogador");
    atualizarAdministrador();
}

Usuario::~Usuario()
{
    delete m_config;
}

Usuario *Usuario::instancia()
{
    static Usuario *unico = new Usuario(nullptr);
    return unico;
}

Usuario *Usuario::create(QQmlEngine *, QJSEngine *)
{
    auto *u = instancia();
    QJSEngine::setObjectOwnership(u, QJSEngine::CppOwnership);
    return u;
}

void Usuario::atualizarAdministrador()
{
    bool admin = false;
    if (const passwd *pw = getpwuid(getuid())) {
        int total = 64;
        std::vector<gid_t> grupos(total);
        if (getgrouplist(pw->pw_name, pw->pw_gid, grupos.data(), &total) < 0) {
            grupos.resize(total);
            getgrouplist(pw->pw_name, pw->pw_gid, grupos.data(), &total);
        }
        // Administrador = membro do grupo sudo.
        if (const group *sudo = getgrnam("sudo")) {
            for (int i = 0; i < total; ++i)
                if (grupos[i] == sudo->gr_gid)
                    admin = true;
        }
    }
    if (admin != m_administrador) {
        m_administrador = admin;
        emit administradorChanged();
    }
}

QString Usuario::apelido() const
{
    return m_config->value(QStringLiteral("perfil/apelido"), m_nomeDoSistema).toString();
}

void Usuario::setApelido(const QString &apelido)
{
    const QString limpo = apelido.trimmed();
    if (limpo.isEmpty() || limpo == this->apelido())
        return;
    m_config->setValue(QStringLiteral("perfil/apelido"), limpo);
    emit perfilChanged();
}

QString Usuario::gerarId()
{
    auto *r = QRandomGenerator::system();
    return QStringLiteral("LB-%1-%2-%3")
        .arg(r->bounded(10000), 4, 10, QLatin1Char('0'))
        .arg(r->bounded(10000), 4, 10, QLatin1Char('0'))
        .arg(r->bounded(10000), 4, 10, QLatin1Char('0'));
}

QString Usuario::idUsuario() const
{
    QString id = m_config->value(QStringLiteral("perfil/idUsuario")).toString();
    // Configuração vinda do nome antigo do projeto: o ID continua o mesmo.
    if (id.isEmpty())
        id = m_config->value(QStringLiteral("perfil/idAspis")).toString();
    if (id.isEmpty() || !m_config->contains(QStringLiteral("perfil/idUsuario"))) {
        if (id.isEmpty())
            id = gerarId();
        m_config->setValue(QStringLiteral("perfil/idUsuario"), id);
    }
    return id;
}

void Usuario::emitirNovoId()
{
    m_config->setValue(QStringLiteral("perfil/idUsuario"), gerarId());
    emit perfilChanged();
}

void Usuario::definirIdDaChave(const QString &id)
{
    if (id.isEmpty() || m_config->value(QStringLiteral("perfil/idUsuario")).toString() == id)
        return;
    m_config->setValue(QStringLiteral("perfil/idUsuario"), id);
    m_config->setValue(QStringLiteral("perfil/idDaChave"), true);
    emit perfilChanged();
}

QColor Usuario::corIcone() const
{
    return m_config->value(QStringLiteral("perfil/cor"), corPadrao).value<QColor>();
}

void Usuario::setCorIcone(const QColor &cor)
{
    if (cor == corIcone())
        return;
    m_config->setValue(QStringLiteral("perfil/cor"), cor.name());
    emit perfilChanged();
}

QString Usuario::desenhoIcone() const
{
    return m_config->value(QStringLiteral("perfil/desenho"), QStringLiteral("letra")).toString();
}

void Usuario::setDesenhoIcone(const QString &desenho)
{
    if (desenho == desenhoIcone())
        return;
    m_config->setValue(QStringLiteral("perfil/desenho"), desenho);
    emit perfilChanged();
}

bool Usuario::primeiroBootConcluido() const
{
    return m_config->value(QStringLiteral("primeiroBoot/concluido"), false).toBool();
}

void Usuario::setPrimeiroBootConcluido(bool concluido)
{
    if (concluido == primeiroBootConcluido())
        return;
    m_config->setValue(QStringLiteral("primeiroBoot/concluido"), concluido);
    m_config->sync();
    emit primeiroBootConcluidoChanged();
}
