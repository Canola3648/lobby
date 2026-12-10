#include "system.h"
#include "systemstate.h"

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
QDBusMessage method(const QString &name, const QString &method, const QVariantList &args = {})
{
    // org.freedesktop.<nome>1 em /org/freedesktop/<nome>1.
    const QString service = QStringLiteral("org.freedesktop.") + name + QLatin1Char('1');
    auto m = QDBusMessage::createMethodCall(service, QStringLiteral("/org/freedesktop/") + name + QLatin1Char('1'), service, method);
    m.setArguments(args);
    m.setInteractiveAuthorizationAllowed(true);
    return m;
}

QVariant prop(const QString &name, const QString &dbusProperty)
{
    const QString service = QStringLiteral("org.freedesktop.") + name + QLatin1Char('1');
    auto m = QDBusMessage::createMethodCall(service, QStringLiteral("/org/freedesktop/") + name + QLatin1Char('1'),
                                            QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    m << service << dbusProperty;
    QDBusReply<QVariant> r = QDBusConnection::systemBus().call(m, QDBus::Block, 2000);
    return r.isValid() ? r.value() : QVariant();
}

QString errorText(const QDBusMessage &r)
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

System::System(QObject *parent)
    : QObject(parent)
{
    refresh();
}

System *System::instance()
{
    static System *single = new System(nullptr);
    return single;
}

System *System::create(QQmlEngine *, QJSEngine *)
{
    auto *s = instance();
    QJSEngine::setObjectOwnership(s, QJSEngine::CppOwnership);
    return s;
}

QString System::describeTimezone(const QString &timezone)
{
    const QTimeZone tz(timezone.toUtf8());
    if (!tz.isValid())
        return timezone;
    const int s = tz.offsetFromUtc(QDateTime::currentDateTimeUtc());
    const QString city = timezone.section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' '));
    return QStringLiteral("(UTC%1%2:%3) %4")
        .arg(s < 0 ? QLatin1Char('-') : QLatin1Char('+'))
        .arg(qAbs(s) / 3600, 2, 10, QLatin1Char('0'))
        .arg(qAbs(s) % 3600 / 60, 2, 10, QLatin1Char('0'))
        .arg(city);
}

void System::refresh()
{
    m_timezone = prop(QStringLiteral("timedate"), QStringLiteral("Timezone")).toString();
    if (m_timezone.isEmpty())
        m_timezone = QString::fromUtf8(QTimeZone::systemTimeZoneId());
    m_ntp = prop(QStringLiteral("timedate"), QStringLiteral("NTP")).toBool();
    m_nickname = prop(QStringLiteral("hostname"), QStringLiteral("PrettyHostname")).toString();
    if (m_nickname.isEmpty())
        m_nickname = prop(QStringLiteral("hostname"), QStringLiteral("Hostname")).toString();
    m_keyboard = prop(QStringLiteral("locale"), QStringLiteral("X11Layout")).toString();
    emit changed();
}

QStringList System::timezones() const
{
    QDBusReply<QStringList> r = QDBusConnection::systemBus().call(method(QStringLiteral("timedate"), QStringLiteral("ListTimezones")), QDBus::Block, 3000);
    if (r.isValid())
        return r.value();
    QStringList list;
    for (const QByteArray &id : QTimeZone::availableTimeZoneIds())
        if (id.contains('/'))
            list << QString::fromUtf8(id);
    return list;
}

void System::call(const QDBusMessage &msg, const QString &success, std::function<void()> after)
{
    m_busy = true;
    emit busyChanged();
    // Assíncrono: o polkit chama o agente deste mesmo processo para pedir a senha.
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, 120000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, success, after](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() != QDBusMessage::ErrorMessage && after) {
            after();
            return;
        }
        m_busy = false;
        emit busyChanged();
        // O relógio da barra usa o fuso da libc: relê depois de mudar.
        tzset();
        refresh();
        SystemState::instance()->updateTime();
        if (r.type() == QDBusMessage::ErrorMessage)
            emit done(false, errorText(r));
        else
            emit done(true, success);
    });
}

void System::setTimezone(const QString &timezone)
{
    call(method(QStringLiteral("timedate"), QStringLiteral("SetTimezone"), { timezone, true }), QStringLiteral("Fuso horário alterado."));
}

void System::setAutomaticTime(bool automatic)
{
    call(method(QStringLiteral("timedate"), QStringLiteral("SetNTP"), { automatic, true }),
           automatic ? QStringLiteral("A data e a hora serão acertadas pela internet.") : QStringLiteral("Hora automática desligada."));
}

void System::setDateTime(int year, int month, int day, int time, int minute)
{
    const QDateTime when(QDate(year, month, day), QTime(time, minute), QTimeZone::systemTimeZone());
    if (!when.isValid()) {
        emit done(false, QStringLiteral("Data inválida."));
        return;
    }
    const qint64 usec = when.toMSecsSinceEpoch() * 1000;
    auto set = [this, usec]() {
        call(method(QStringLiteral("timedate"), QStringLiteral("SetTime"), { usec, false, true }), QStringLiteral("Data e hora alteradas."));
    };
    if (m_ntp) // com NTP ligado, o timedated recusa SetTime
        call(method(QStringLiteral("timedate"), QStringLiteral("SetNTP"), { false, true }), QString(), set);
    else
        set();
}

void System::setNickname(const QString &nickname)
{
    call(method(QStringLiteral("hostname"), QStringLiteral("SetPrettyHostname"), { nickname.trimmed(), true }),
           QStringLiteral("Apelido do aparelho alterado."));
}

void System::setKeyboard(const QString &layout)
{
    // layout, modelo, variante, opções, converter para o console, interativo.
    call(method(QStringLiteral("locale"), QStringLiteral("SetX11Keyboard"), { layout, QString(), QString(), QString(), true, true }),
           QStringLiteral("Layout do teclado alterado. Vale a partir da próxima vez que o Lobby abrir."));
}
