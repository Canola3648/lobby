#include "desempenho.h"

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QJSEngine>

namespace {
const QString caminho = QStringLiteral("/org/freedesktop/UPower/PowerProfiles");
const QString servicoNovo = QStringLiteral("org.freedesktop.UPower.PowerProfiles");
const QString servicoAntigo = QStringLiteral("net.hadess.PowerProfiles");
const QString propriedades = QStringLiteral("org.freedesktop.DBus.Properties");
constexpr int prazoMs = 3000;

// Ordem de exibição, do mais econômico ao mais rápido.
int ordem(const QString &p)
{
    if (p == QLatin1String("power-saver"))
        return 0;
    if (p == QLatin1String("balanced"))
        return 1;
    if (p == QLatin1String("performance"))
        return 2;
    return 3;
}
} // namespace

Desempenho::Desempenho(const QDBusConnection &barramento, QObject *parent)
    : QObject(parent)
    , m_barramento(barramento)
{
    if (!m_barramento.isConnected())
        return;
    for (const QString &s : { servicoNovo, servicoAntigo })
        m_barramento.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                             QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"), QStringList { s },
                             QString(), this, SLOT(donoMudou(QString, QString, QString)));
    procurar();
}

Desempenho *Desempenho::instancia()
{
    static Desempenho *unico = new Desempenho(QDBusConnection::systemBus(), nullptr);
    return unico;
}

Desempenho *Desempenho::create(QQmlEngine *, QJSEngine *)
{
    auto *d = instancia();
    QJSEngine::setObjectOwnership(d, QJSEngine::CppOwnership);
    return d;
}

QString Desempenho::nome(const QString &perfil)
{
    if (perfil == QLatin1String("power-saver"))
        return QStringLiteral("Economia");
    if (perfil == QLatin1String("balanced"))
        return QStringLiteral("Equilibrado");
    if (perfil == QLatin1String("performance"))
        return QStringLiteral("Desempenho");
    return perfil;
}

void Desempenho::procurar()
{
    const QString antes = m_servico;
    m_servico.clear();
    if (auto *iface = m_barramento.interface()) {
        for (const QString &s : { servicoNovo, servicoAntigo })
            if (iface->isServiceRegistered(s)) {
                m_servico = s;
                break;
            }
    }
    if (m_servico.isEmpty()) {
        m_perfis.clear();
        m_perfil.clear();
        emit mudou();
        return;
    }
    if (m_servico != antes) {
        if (!antes.isEmpty())
            m_barramento.disconnect(antes, caminho, propriedades, QStringLiteral("PropertiesChanged"), this,
                                    SLOT(propriedadesMudaram(QString, QVariantMap, QStringList)));
        m_barramento.connect(m_servico, caminho, propriedades, QStringLiteral("PropertiesChanged"), this,
                             SLOT(propriedadesMudaram(QString, QVariantMap, QStringList)));
    }
    lerTudo();
}

void Desempenho::lerTudo()
{
    auto m = QDBusMessage::createMethodCall(m_servico, caminho, propriedades, QStringLiteral("GetAll"));
    m << m_servico; // a interface tem o mesmo nome do serviço
    auto *vigia = new QDBusPendingCallWatcher(m_barramento.asyncCall(m, prazoMs), this);
    connect(vigia, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *v) {
        v->deleteLater();
        QDBusPendingReply<QVariantMap> r = *v;
        if (r.isValid())
            aplicar(r.value());
    });
}

void Desempenho::aplicar(const QVariantMap &props)
{
    if (props.contains(QStringLiteral("ActiveProfile")))
        m_perfil = props.value(QStringLiteral("ActiveProfile")).toString();
    if (props.contains(QStringLiteral("Profiles"))) {
        // aa{sv}: cada perfil é um dicionário com a chave "Profile".
        QStringList lista;
        const auto arg = props.value(QStringLiteral("Profiles")).value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            QVariantMap item;
            arg >> item;
            const QString p = item.value(QStringLiteral("Profile")).toString();
            if (!p.isEmpty() && !lista.contains(p))
                lista << p;
        }
        arg.endArray();
        std::sort(lista.begin(), lista.end(), [](const QString &a, const QString &b) { return ordem(a) < ordem(b); });
        m_perfis = lista;
    }
    emit mudou();
}

void Desempenho::propriedadesMudaram(const QString &, const QVariantMap &mudadas, const QStringList &invalidadas)
{
    if (!invalidadas.isEmpty())
        lerTudo();
    else
        aplicar(mudadas);
}

void Desempenho::donoMudou(const QString &, const QString &, const QString &)
{
    procurar();
}

void Desempenho::definir(const QString &perfil)
{
    if (!disponivel() || !m_perfis.contains(perfil) || perfil == m_perfil)
        return;
    auto m = QDBusMessage::createMethodCall(m_servico, caminho, propriedades, QStringLiteral("Set"));
    m << m_servico << QStringLiteral("ActiveProfile") << QVariant::fromValue(QDBusVariant(perfil));
    m.setInteractiveAuthorizationAllowed(true);
    // Mostra já; se falhar, volta ao que o serviço disser.
    const QString antes = m_perfil;
    m_perfil = perfil;
    emit mudou();
    auto *vigia = new QDBusPendingCallWatcher(m_barramento.asyncCall(m, 60000), this);
    connect(vigia, &QDBusPendingCallWatcher::finished, this, [this, antes](QDBusPendingCallWatcher *v) {
        v->deleteLater();
        if (v->isError()) {
            m_perfil = antes;
            emit mudou();
            emit falhou(QStringLiteral("Não foi possível trocar o perfil de desempenho."));
            lerTudo();
        }
    });
}

void Desempenho::proximo()
{
    if (!disponivel())
        return;
    const qsizetype i = m_perfis.indexOf(m_perfil);
    definir(m_perfis.at((i + 1) % m_perfis.size()));
}
