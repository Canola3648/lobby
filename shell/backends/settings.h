// Settings: Lobby preferences that do not belong to a system service (theme,
// lock, sleep mode, notifications, controllers...). Kept in
// ~/.config/Lobby/lblaunch.ini, together with the User profile.
#pragma once

#include <QHash>
#include <QObject>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QSettings;

class Settings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Changes on every update. In bindings, pass it as the second argument so
    // the value is read again: Settings.value("x", Settings.revision).
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // Shortcuts for what other screens check all the time.
    Q_PROPERTY(bool lightTheme READ lightTheme NOTIFY changed)
    Q_PROPERTY(bool blockInSleep READ blockInSleep NOTIFY changed)
    // Idle minutes until automatic sleep mode (0 = never).
    Q_PROPERTY(int automaticSleep READ automaticSleep NOTIFY changed)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    explicit Settings(QObject *parent);
    ~Settings() override;
    static Settings *instance();
    static Settings *create(QQmlEngine *, QJSEngine *);

    int revision() const { return m_revision; }
    bool lightTheme() const { return value(QStringLiteral("theme")).toString() == QLatin1String("light"); }
    bool blockInSleep() const { return value(QStringLiteral("lock/onSleep")).toBool(); }
    int automaticSleep() const { return value(QStringLiteral("sleep/automatic")).toInt(); }

    // Stored value, in the same type as the default (INI stores everything as
    // text).
    Q_INVOKABLE QVariant value(const QString &key, int revision = 0) const;
    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE QVariant defaultValue(const QString &key) const { return m_patterns.value(key); }
    // Deletes the Lobby preferences (the profile and the first boot stay).
    Q_INVOKABLE void restoreDefaults();

    QString version() const;
    // Latest warnings and errors from the session log (most recent first).
    Q_INVOKABLE QStringList errorsHistory(int max = 50) const;
    // To show only what the device has (e.g. /sys/class/nfc).
    Q_INVOKABLE bool exists(const QString &path) const;

signals:
    void changed(const QString &key);

private:
    QSettings *m_config;
    QHash<QString, QVariant> m_patterns;
    int m_revision = 0;
};
