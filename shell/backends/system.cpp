#include "system.h"
#include "i18n.h"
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
    // org.freedesktop.<name>1 at /org/freedesktop/<name>1.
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
        return trUi("The change was not authorized.");
    if (n.contains(QLatin1String("NoReply")))
        return trUi("The system took too long to respond.");
    return trUi("Could not apply the change.\n") + r.errorMessage();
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
    // Asynchronous: polkit calls the agent in this same process to ask for the
    // password.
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
        // The bar clock uses the libc time zone: read it again after changing.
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
    call(method(QStringLiteral("timedate"), QStringLiteral("SetTimezone"), { timezone, true }), trUi("Time zone changed."));
}

void System::setAutomaticTime(bool automatic)
{
    call(method(QStringLiteral("timedate"), QStringLiteral("SetNTP"), { automatic, true }),
           automatic ? trUi("The date and time will be set from the internet.") : trUi("Automatic time turned off."));
}

void System::setDateTime(int year, int month, int day, int time, int minute)
{
    const QDateTime when(QDate(year, month, day), QTime(time, minute), QTimeZone::systemTimeZone());
    if (!when.isValid()) {
        emit done(false, trUi("Invalid date."));
        return;
    }
    const qint64 usec = when.toMSecsSinceEpoch() * 1000;
    auto set = [this, usec]() {
        call(method(QStringLiteral("timedate"), QStringLiteral("SetTime"), { usec, false, true }), trUi("Date and time changed."));
    };
    if (m_ntp) // with NTP on, timedated refuses SetTime
        call(method(QStringLiteral("timedate"), QStringLiteral("SetNTP"), { false, true }), QString(), set);
    else
        set();
}

void System::setNickname(const QString &nickname)
{
    call(method(QStringLiteral("hostname"), QStringLiteral("SetPrettyHostname"), { nickname.trimmed(), true }),
           trUi("Device nickname changed."));
}

void System::setKeyboard(const QString &layout)
{
    // layout, model, variant, options, convert for the console, interactive.
    call(method(QStringLiteral("locale"), QStringLiteral("SetX11Keyboard"), { layout, QString(), QString(), QString(), true, true }),
           trUi("Keyboard layout changed. It takes effect the next time Lobby starts."));
}
