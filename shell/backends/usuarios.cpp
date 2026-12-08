#include "usuarios.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QJSEngine>
#include <QRandomGenerator>
#include <QRegularExpression>

#include <crypt.h>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>
#include <vector>

namespace {
const QString servico = QStringLiteral("org.freedesktop.Accounts");

QDBusMessage metodo(const QString &caminho, const QString &iface, const QString &nome, const QVariantList &args)
{
    auto m = QDBusMessage::createMethodCall(servico, caminho, iface, nome);
    m.setArguments(args);
    m.setInteractiveAuthorizationAllowed(true);
    return m;
}

bool noGrupoSudo(const passwd *pw)
{
    const group *sudo = getgrnam("sudo");
    if (!sudo)
        return false;
    int total = 64;
    std::vector<gid_t> grupos(total);
    if (getgrouplist(pw->pw_name, pw->pw_gid, grupos.data(), &total) < 0) {
        grupos.resize(total);
        getgrouplist(pw->pw_name, pw->pw_gid, grupos.data(), &total);
    }
    for (int i = 0; i < total; ++i)
        if (grupos[i] == sudo->gr_gid)
            return true;
    return false;
}

// Senha no formato do /etc/shadow (yescrypt, o padrão do Debian).
QByteArray cifrar(const QString &senha)
{
    char sal[CRYPT_GENSALT_OUTPUT_SIZE];
    if (!crypt_gensalt_rn("$y$", 0, nullptr, 0, sal, sizeof sal))
        return {};
    crypt_data dados {};
    const char *r = crypt_r(senha.toUtf8().constData(), sal, &dados);
    return r && r[0] != '*' ? QByteArray(r) : QByteArray();
}

QString erroEmTexto(const QDBusMessage &r)
{
    const QString n = r.errorName();
    if (n.contains(QLatin1String("PermissionDenied")) || n.contains(QLatin1String("NotAuthorized")) || n.contains(QLatin1String("AccessDenied")))
        return QStringLiteral("A mudança não foi autorizada.");
    if (n.contains(QLatin1String("UserExists")))
        return QStringLiteral("Já existe um usuário com esse login.");
    return QStringLiteral("Não foi possível concluir.\n") + r.errorMessage();
}
} // namespace

Usuarios::Usuarios(QObject *parent)
    : QObject(parent)
{
    auto *i = QDBusConnection::systemBus().interface();
    // O AccountsService é ativado pelo D-Bus: basta estar instalado.
    m_disponivel = i && (i->isServiceRegistered(servico).value() || i->activatableServiceNames().value().contains(servico));
    atualizar();
}

Usuarios *Usuarios::instancia()
{
    static Usuarios *unico = new Usuarios(nullptr);
    return unico;
}

Usuarios *Usuarios::create(QQmlEngine *, QJSEngine *)
{
    auto *u = instancia();
    QJSEngine::setObjectOwnership(u, QJSEngine::CppOwnership);
    return u;
}

bool Usuarios::loginValido(const QString &login)
{
    static const QRegularExpression re(QStringLiteral("^[a-z][a-z0-9_-]{0,31}$"));
    return re.match(login).hasMatch();
}

void Usuarios::atualizar()
{
    QVariantList lista;
    const uid_t eu = getuid();
    setpwent();
    while (const passwd *pw = getpwent()) {
        // Pessoas: UID de 1000 a 59999 e shell de login.
        const QString shell = QString::fromLocal8Bit(pw->pw_shell);
        if (pw->pw_uid < 1000 || pw->pw_uid >= 60000 || shell.endsWith(QLatin1String("nologin")) || shell.endsWith(QLatin1String("false")))
            continue;
        const QString login = QString::fromLocal8Bit(pw->pw_name);
        QString nome = QString::fromLocal8Bit(pw->pw_gecos).section(QLatin1Char(','), 0, 0).trimmed();
        lista.append(QVariantMap{ { QStringLiteral("login"), login },
                                  { QStringLiteral("nome"), nome.isEmpty() ? login : nome },
                                  { QStringLiteral("uid"), static_cast<int>(pw->pw_uid) },
                                  { QStringLiteral("administrador"), noGrupoSudo(pw) },
                                  { QStringLiteral("eu"), pw->pw_uid == eu } });
    }
    endpwent();
    m_lista = lista;
    emit listaChanged();
}

void Usuarios::chamar(const QDBusMessage &msg, std::function<void(const QDBusMessage &)> sucesso)
{
    if (!m_ocupado) {
        m_ocupado = true;
        emit ocupadoChanged();
    }
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, 120000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, sucesso](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() == QDBusMessage::ErrorMessage)
            terminar(false, erroEmTexto(r));
        else
            sucesso(r);
    });
}

void Usuarios::terminar(bool ok, const QString &mensagem)
{
    m_ocupado = false;
    emit ocupadoChanged();
    atualizar();
    emit concluido(ok, mensagem);
}

void Usuarios::criar(const QString &login, const QString &nome, const QString &senha, bool administrador)
{
    if (!loginValido(login)) {
        emit concluido(false, QStringLiteral("O login deve começar com letra e ter só letras minúsculas, números, - ou _."));
        return;
    }
    if (senha.length() < 4) {
        emit concluido(false, QStringLiteral("A senha precisa ter pelo menos 4 caracteres."));
        return;
    }
    const QByteArray cifrada = cifrar(senha);
    if (cifrada.isEmpty()) {
        emit concluido(false, QStringLiteral("Não foi possível preparar a senha."));
        return;
    }
    // CreateUser(login, nome completo, tipo: 0 comum, 1 administrador).
    chamar(metodo(QStringLiteral("/org/freedesktop/Accounts"), servico, QStringLiteral("CreateUser"),
                  { login, nome.trimmed().isEmpty() ? login : nome.trimmed(), administrador ? 1 : 0 }),
           [this, cifrada, login](const QDBusMessage &r) {
               const QString caminho = r.arguments().value(0).value<QDBusObjectPath>().path();
               chamar(metodo(caminho, servico + QStringLiteral(".User"), QStringLiteral("SetPassword"), { QString::fromLatin1(cifrada), QString() }),
                      [this, login](const QDBusMessage &) { terminar(true, QStringLiteral("Usuário %1 criado.").arg(login)); });
           });
}

void Usuarios::remover(int uid, bool apagarArquivos)
{
    if (static_cast<uid_t>(uid) == getuid()) {
        emit concluido(false, QStringLiteral("Não é possível remover o usuário em uso."));
        return;
    }
    chamar(metodo(QStringLiteral("/org/freedesktop/Accounts"), servico, QStringLiteral("DeleteUser"), { static_cast<qint64>(uid), apagarArquivos }),
           [this](const QDBusMessage &) { terminar(true, QStringLiteral("Usuário removido.")); });
}
