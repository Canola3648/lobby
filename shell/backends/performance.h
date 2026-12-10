// Desempenho: perfis de energia pelo power-profiles-daemon (ou tuned-ppd,
// que fala a mesma interface): Economia, Equilibrado e Desempenho. Existe
// em x64 e ARM64; sem o serviço, a opção some (regra 2 do projeto).
// D-Bus do sistema: org.freedesktop.UPower.PowerProfiles (e o nome antigo
// net.hadess.PowerProfiles). Trocar o perfil pode passar pelo polkit, que
// tem o agente neste mesmo processo: por isso tudo é assíncrono.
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
    // "power-saver", "balanced" ou "performance".
    Q_PROPERTY(QString profile READ profile NOTIFY changed)
    Q_PROPERTY(QString profileName READ profileName NOTIFY changed)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY changed)

public:
    // barramento: o do sistema; os testes passam o da sessão com um serviço falso.
    Performance(const QDBusConnection &bus, QObject *parent);
    static Performance *instance();
    static Performance *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return !m_service.isEmpty() && !m_profiles.isEmpty(); }
    QString profile() const { return m_profile; }
    QString profileName() const { return name(m_profile); }
    QStringList profiles() const { return m_profiles; }

    Q_INVOKABLE static QString name(const QString &profile);
    Q_INVOKABLE void set(const QString &profile);
    // O próximo da lista (Economia → Equilibrado → Desempenho → Economia).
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
