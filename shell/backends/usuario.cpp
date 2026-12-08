#include "usuario.h"

#include <QJSEngine>
#include <grp.h>
#include <pwd.h>
#include <unistd.h>
#include <vector>

Usuario::Usuario(QObject *parent)
    : QObject(parent)
{
    const passwd *pw = getpwuid(getuid());
    if (pw) {
        // Apelido = primeiro campo do GECOS (nome completo); sem ele, o login.
        const QString gecos = QString::fromLocal8Bit(pw->pw_gecos).section(QLatin1Char(','), 0, 0).trimmed();
        m_apelido = gecos.isEmpty() ? QString::fromLocal8Bit(pw->pw_name) : gecos;

        // Administrador = membro do grupo sudo.
        int total = 64;
        std::vector<gid_t> grupos(total);
        if (getgrouplist(pw->pw_name, pw->pw_gid, grupos.data(), &total) < 0) {
            grupos.resize(total);
            getgrouplist(pw->pw_name, pw->pw_gid, grupos.data(), &total);
        }
        if (const group *sudo = getgrnam("sudo")) {
            for (int i = 0; i < total; ++i)
                if (grupos[i] == sudo->gr_gid)
                    m_administrador = true;
        }
    }
    if (m_apelido.isEmpty())
        m_apelido = QStringLiteral("Jogador");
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
