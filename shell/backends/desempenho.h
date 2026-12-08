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

class Desempenho : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool disponivel READ disponivel NOTIFY mudou)
    // "power-saver", "balanced" ou "performance".
    Q_PROPERTY(QString perfil READ perfil NOTIFY mudou)
    Q_PROPERTY(QString nomePerfil READ nomePerfil NOTIFY mudou)
    Q_PROPERTY(QStringList perfis READ perfis NOTIFY mudou)

public:
    // barramento: o do sistema; os testes passam o da sessão com um serviço falso.
    Desempenho(const QDBusConnection &barramento, QObject *parent);
    static Desempenho *instancia();
    static Desempenho *create(QQmlEngine *, QJSEngine *);

    bool disponivel() const { return !m_servico.isEmpty() && !m_perfis.isEmpty(); }
    QString perfil() const { return m_perfil; }
    QString nomePerfil() const { return nome(m_perfil); }
    QStringList perfis() const { return m_perfis; }

    Q_INVOKABLE static QString nome(const QString &perfil);
    Q_INVOKABLE void definir(const QString &perfil);
    // O próximo da lista (Economia → Equilibrado → Desempenho → Economia).
    Q_INVOKABLE void proximo();

signals:
    void mudou();
    void falhou(const QString &mensagem);

private slots:
    void propriedadesMudaram(const QString &interface, const QVariantMap &mudadas, const QStringList &invalidadas);
    void donoMudou(const QString &nome, const QString &antigo, const QString &novo);

private:
    void procurar();
    void lerTudo();
    void aplicar(const QVariantMap &props);

    QDBusConnection m_barramento;
    QString m_servico;
    QString m_perfil;
    QStringList m_perfis;
};
