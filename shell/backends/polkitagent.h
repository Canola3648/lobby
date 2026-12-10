// AgentePolkit: o próprio Lobby é o agente de autenticação do polkit. Quando
// algo protegido é pedido (fuso horário, apelido do aparelho, criar usuário,
// atualizar o sistema...), o polkit chama este agente e o Main mostra o
// cartão de senha (CartaoSenha). Senha errada: o cartão balança e pede de novo.
#pragma once

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

#include <PolkitQt1/Agent/Listener>
#include <PolkitQt1/Details>
#include <PolkitQt1/Agent/Session>
#include <PolkitQt1/Identity>

class QQmlEngine;
class QJSEngine;

class PolkitAgent : public PolkitQt1::Agent::Listener
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool registered READ registered CONSTANT)
    Q_PROPERTY(bool asking READ asking NOTIFY currentRequestChanged)
    Q_PROPERTY(QString message READ message NOTIFY currentRequestChanged)
    // Quem precisa digitar a senha (login).
    Q_PROPERTY(QString user READ user NOTIFY currentRequestChanged)
    // true enquanto confere a senha.
    Q_PROPERTY(bool checking READ checking NOTIFY checkingChanged)

public:
    explicit PolkitAgent(QObject *parent);
    static PolkitAgent *instance();
    static PolkitAgent *create(QQmlEngine *, QJSEngine *);

    bool registered() const { return m_registered; }
    bool asking() const { return m_result != nullptr; }
    QString message() const { return m_message; }
    QString user() const;
    bool checking() const { return m_checking; }

    Q_INVOKABLE void reply(const QString &password);
    Q_INVOKABLE void cancel();

    // Para os testes: escolhe quem autentica (o próprio usuário, se puder).
    static int chooseIdentity(const QStringList &users, const QString &self);

signals:
    void currentRequestChanged();
    void checkingChanged();
    void wrongPassword();

public slots:
    void initiateAuthentication(const QString &actionId, const QString &message, const QString &iconName,
                                const PolkitQt1::Details &details, const QString &cookie,
                                const PolkitQt1::Identity::List &identities, PolkitQt1::Agent::AsyncResult *result) override;
    bool initiateAuthenticationFinish() override;
    void cancelAuthentication() override;

private:
    void startSession();
    void end();

    bool m_registered = false;
    QString m_message;
    QString m_cookie;
    PolkitQt1::Identity m_identity;
    PolkitQt1::Agent::AsyncResult *m_result = nullptr;
    QPointer<PolkitQt1::Agent::Session> m_session;
    QString m_pendingPassword;
    bool m_waiting = false;
    bool m_checking = false;
};
