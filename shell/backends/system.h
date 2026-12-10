// System: date and time, time zone (timedated), device nickname (hostnamed) and
// physical keyboard layout (localed). Changes go through polkit, which asks for
// the administrator password on the Lobby card.
#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <functional>

class QQmlEngine;
class QJSEngine;
class QDBusMessage;

class System : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString timezone READ timezone NOTIFY changed)             // "America/Sao_Paulo"
    Q_PROPERTY(QString readableTimezone READ readableTimezone NOTIFY changed) // "(UTC-03:00) Sao Paulo"
    Q_PROPERTY(bool automaticTime READ automaticTime NOTIFY changed)
    Q_PROPERTY(QString deviceNickname READ deviceNickname NOTIFY changed)
    Q_PROPERTY(QString keyboard READ keyboard NOTIFY changed)       // layout XKB: "br", "us"...
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit System(QObject *parent);
    static System *instance();
    static System *create(QQmlEngine *, QJSEngine *);

    QString timezone() const { return m_timezone; }
    QString readableTimezone() const { return describeTimezone(m_timezone); }
    bool automaticTime() const { return m_ntp; }
    QString deviceNickname() const { return m_nickname; }
    QString keyboard() const { return m_keyboard; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QStringList timezones() const;
    Q_INVOKABLE void setTimezone(const QString &timezone);
    Q_INVOKABLE void setAutomaticTime(bool automatic);
    // Local date and time chosen by hand (turns off automatic time first).
    Q_INVOKABLE void setDateTime(int year, int month, int day, int time, int minute);
    Q_INVOKABLE void setNickname(const QString &nickname);
    Q_INVOKABLE void setKeyboard(const QString &layout);

    static QString describeTimezone(const QString &timezone);
    Q_INVOKABLE QString readable(const QString &timezone) const { return describeTimezone(timezone); }

signals:
    void changed();
    void busyChanged();
    void done(bool ok, const QString &message);

private:
    void call(const QDBusMessage &msg, const QString &success, std::function<void()> after = {});
    QString m_timezone;
    bool m_ntp = false;
    QString m_nickname;
    QString m_keyboard;
    bool m_busy = false;
};
