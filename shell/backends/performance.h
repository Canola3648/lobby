// Performance: power profiles through power-profiles-daemon (or tuned-ppd,
// which speaks the same interface): Power saver, Balanced and Performance.
// Exists on x64 and ARM64; without the service, the option disappears (project
// rule 2). System D-Bus: org.freedesktop.UPower.PowerProfiles (and the old name
// net.hadess.PowerProfiles). Changing the profile may go through polkit, which
// has its agent in this same process: that is why everything is asynchronous.
#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QDBusMessage;

class Performance : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY changed)
    // "power-saver", "balanced" or "performance".
    Q_PROPERTY(QString profile READ profile NOTIFY changed)
    Q_PROPERTY(QString profileName READ profileName NOTIFY changed)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY changed)

public:
    // bus: the system one; the tests pass the session one with a fake service.
    Performance(const QDBusConnection &bus, QObject *parent);
    static Performance *instance();
    static Performance *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return !m_service.isEmpty() && !m_profiles.isEmpty(); }
    QString profile() const { return m_profile; }
    QString profileName() const { return name(m_profile); }
    QStringList profiles() const { return m_profiles; }

    Q_INVOKABLE static QString name(const QString &profile);
    Q_INVOKABLE void set(const QString &profile);
    // The next one in the list (Power saver → Balanced → Performance → Power
    // saver).
    Q_INVOKABLE void next();

signals:
    void changed();
    void failed(const QString &message);

private slots:
    void dbusPropertiesChanged(const QString &interface, const QVariantMap &changedProps, const QStringList &invalidated);
    void ownerChanged(const QString &name, const QString &old, const QString &newOne);

private:
    void search();
    void readAll();
    void apply(const QVariantMap &props);

    QDBusConnection m_bus;
    QString m_service;
    QString m_profile;
    QStringList m_profiles;
};
