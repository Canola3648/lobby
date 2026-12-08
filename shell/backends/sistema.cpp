#include "sistema.h"
#include "estadosistema.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDateTime>
#include <QJSEngine>
#include <QTimeZone>
#include <functional>
#include <time.h>

namespace {
QDBusMessage metodo(const QString &nome, const QString &metodo, const QVariantList &args = {})
{
    // org.freedesktop.<nome>1 em /org/freedesktop/<nome>1.
    const QString servico = QStringLiteral("org.freedesktop.") + nome + QLatin1Char('1');
    auto m = QDBusMessage::createMethodCall(servico, QStringLiteral("/org/freedesktop/") + nome + QLatin1Char('1'), servico, metodo);
    m.setArguments(args);
    m.setInteractiveAuthorizationAllowed(true);
    return m;
}

QVariant prop(const QString &nome, const QString &propriedade)
{
    const QString servico = QStringLiteral("org.freedesktop.") + nome + QLatin1Char('1');
    auto m = QDBusMessage::createMethodCall(servico, QStringLiteral("/org/freedesktop/") + nome + QLatin1Char('1'),
                                            QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    m << servico << propriedade;
    QDBusReply<QVariant> r = QDBusConnection::systemBus().call(m, QDBus::Block, 2000);
    return r.isValid() ? r.value() : QVariant();
}

QString erroEmTexto(const QDBusMessage &r)
{
    const QString n = r.errorName();
    if (n.contains(QLatin1String("AccessDenied")) || n.contains(QLatin1String("NotAuthorized"))
        || n.contains(QLatin1String("InteractiveAuthorizationRequired")))
        return QStringLiteral("A mudança não foi autorizada.");
    if (n.contains(QLatin1String("NoReply")))
        return QStringLiteral("O sistema demorou demais para responder.");
    return QStringLiteral("Não foi possível aplicar a mudança.\n") + r.errorMessage();
}
} // namespace

Sistema::Sistema(QObject *parent)
    : QObject(parent)
{
    atualizar();
}

Sistema *Sistema::instancia()
{
    static Sistema *unico = new Sistema(nullptr);
    return unico;
}

Sistema *Sistema::create(QQmlEngine *, QJSEngine *)
{
    auto *s = instancia();
    QJSEngine::setObjectOwnership(s, QJSEngine::CppOwnership);
    return s;
}

QString Sistema::descreverFuso(const QString &fuso)
{
    const QTimeZone tz(fuso.toUtf8());
    if (!tz.isValid())
        return fuso;
    const int s = tz.offsetFromUtc(QDateTime::currentDateTimeUtc());
    const QString cidade = fuso.section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' '));
    return QStringLiteral("(UTC%1%2:%3) %4")
        .arg(s < 0 ? QLatin1Char('-') : QLatin1Char('+'))
        .arg(qAbs(s) / 3600, 2, 10, QLatin1Char('0'))
        .arg(qAbs(s) % 3600 / 60, 2, 10, QLatin1Char('0'))
        .arg(cidade);
}

void Sistema::atualizar()
{
    m_fuso = prop(QStringLiteral("timedate"), QStringLiteral("Timezone")).toString();
    if (m_fuso.isEmpty())
        m_fuso = QString::fromUtf8(QTimeZone::systemTimeZoneId());
    m_ntp = prop(QStringLiteral("timedate"), QStringLiteral("NTP")).toBool();
    m_apelido = prop(QStringLiteral("hostname"), QStringLiteral("PrettyHostname")).toString();
    if (m_apelido.isEmpty())
        m_apelido = prop(QStringLiteral("hostname"), QStringLiteral("Hostname")).toString();
    m_teclado = prop(QStringLiteral("locale"), QStringLiteral("X11Layout")).toString();
    emit mudou();
}

QStringList Sistema::fusos() const
{
    QDBusReply<QStringList> r = QDBusConnection::systemBus().call(metodo(QStringLiteral("timedate"), QStringLiteral("ListTimezones")), QDBus::Block, 3000);
    if (r.isValid())
        return r.value();
    QStringList lista;
    for (const QByteArray &id : QTimeZone::availableTimeZoneIds())
        if (id.contains('/'))
            lista << QString::fromUtf8(id);
    return lista;
}

void Sistema::chamar(const QDBusMessage &msg, const QString &sucesso, std::function<void()> depois)
{
    m_ocupado = true;
    emit ocupadoChanged();
    // Assíncrono: o polkit chama o agente deste mesmo processo para pedir a senha.
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, 120000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, sucesso, depois](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() != QDBusMessage::ErrorMessage && depois) {
            depois();
            return;
        }
        m_ocupado = false;
        emit ocupadoChanged();
        // O relógio da barra usa o fuso da libc: relê depois de mudar.
        tzset();
        atualizar();
        EstadoSistema::instancia()->atualizarHora();
        if (r.type() == QDBusMessage::ErrorMessage)
            emit concluido(false, erroEmTexto(r));
        else
            emit concluido(true, sucesso);
    });
}

void Sistema::definirFuso(const QString &fuso)
{
    chamar(metodo(QStringLiteral("timedate"), QStringLiteral("SetTimezone"), { fuso, true }), QStringLiteral("Fuso horário alterado."));
}

void Sistema::definirHoraAutomatica(bool automatica)
{
    chamar(metodo(QStringLiteral("timedate"), QStringLiteral("SetNTP"), { automatica, true }),
           automatica ? QStringLiteral("A data e a hora serão acertadas pela internet.") : QStringLiteral("Hora automática desligada."));
}

void Sistema::definirDataHora(int ano, int mes, int dia, int hora, int minuto)
{
    const QDateTime quando(QDate(ano, mes, dia), QTime(hora, minuto), QTimeZone::systemTimeZone());
    if (!quando.isValid()) {
        emit concluido(false, QStringLiteral("Data inválida."));
        return;
    }
    const qint64 usec = quando.toMSecsSinceEpoch() * 1000;
    auto definir = [this, usec]() {
        chamar(metodo(QStringLiteral("timedate"), QStringLiteral("SetTime"), { usec, false, true }), QStringLiteral("Data e hora alteradas."));
    };
    if (m_ntp) // com NTP ligado, o timedated recusa SetTime
        chamar(metodo(QStringLiteral("timedate"), QStringLiteral("SetNTP"), { false, true }), QString(), definir);
    else
        definir();
}

void Sistema::definirApelido(const QString &apelido)
{
    chamar(metodo(QStringLiteral("hostname"), QStringLiteral("SetPrettyHostname"), { apelido.trimmed(), true }),
           QStringLiteral("Apelido do aparelho alterado."));
}

void Sistema::definirTeclado(const QString &layout)
{
    // layout, modelo, variante, opções, converter para o console, interativo.
    chamar(metodo(QStringLiteral("locale"), QStringLiteral("SetX11Keyboard"), { layout, QString(), QString(), QString(), true, true }),
           QStringLiteral("Layout do teclado alterado. Vale a partir da próxima vez que o Aspis abrir."));
}
