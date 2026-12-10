// Configuracoes: preferências do Lobby que não pertencem a um serviço do
// sistema (tema, bloqueio, modo repouso, notificações, controles...).
// Guardadas em ~/.config/Lobby/lblaunch.ini, junto com o perfil do Usuario.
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

    // Muda a cada alteração. Em bindings, passe-a como segundo argumento para
    // o valor ser relido: Configuracoes.valor("x", Configuracoes.revisao).
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // Atalhos para o que outras telas consultam o tempo todo.
    Q_PROPERTY(bool lightTheme READ lightTheme NOTIFY changed)
    Q_PROPERTY(bool blockInSleep READ blockInSleep NOTIFY changed)
    // Minutos sem uso até o modo repouso automático (0 = nunca).
    Q_PROPERTY(int automaticSleep READ automaticSleep NOTIFY changed)
    Q_PROPERTY(QString version READ version CONSTANT)

public:
    explicit Settings(QObject *parent);
    ~Settings() override;
    static Settings *instance();
    static Settings *create(QQmlEngine *, QJSEngine *);

    int revision() const { return m_revision; }
    bool lightTheme() const { return value(QStringLiteral("theme")).toString() == QLatin1String("isLight"); }
    bool blockInSleep() const { return value(QStringLiteral("lock/onSleep")).toBool(); }
    int automaticSleep() const { return value(QStringLiteral("sleep/automatic")).toInt(); }

    // Valor guardado, no mesmo tipo do padrão (o INI guarda tudo como texto).
    Q_INVOKABLE QVariant value(const QString &key, int revision = 0) const;
    Q_INVOKABLE void set(const QString &key, const QVariant &value);
    Q_INVOKABLE QVariant defaultValue(const QString &key) const { return m_patterns.value(key); }
    // Apaga as preferências do Lobby (o perfil e o primeiro boot ficam).
    Q_INVOKABLE void restoreDefaults();

    QString version() const;
    // Últimos avisos e erros do registro da sessão (mais recentes primeiro).
    Q_INVOKABLE QStringList errorsHistory(int max = 50) const;
    // Para mostrar só o que o aparelho tem (ex.: /sys/class/nfc).
    Q_INVOKABLE bool exists(const QString &path) const;

signals:
    void changed(const QString &key);

private:
    QSettings *m_config;
    QHash<QString, QVariant> m_patterns;
    int m_revision = 0;
};
