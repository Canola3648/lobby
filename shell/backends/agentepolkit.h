// AgentePolkit: o próprio Aspis é o agente de autenticação do polkit. Quando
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

class AgentePolkit : public PolkitQt1::Agent::Listener
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool registrado READ registrado CONSTANT)
    Q_PROPERTY(bool pedindo READ pedindo NOTIFY pedidoChanged)
    Q_PROPERTY(QString mensagem READ mensagem NOTIFY pedidoChanged)
    // Quem precisa digitar a senha (login).
    Q_PROPERTY(QString usuario READ usuario NOTIFY pedidoChanged)
    // true enquanto confere a senha.
    Q_PROPERTY(bool conferindo READ conferindo NOTIFY conferindoChanged)

public:
    explicit AgentePolkit(QObject *parent);
    static AgentePolkit *instancia();
    static AgentePolkit *create(QQmlEngine *, QJSEngine *);

    bool registrado() const { return m_registrado; }
    bool pedindo() const { return m_resultado != nullptr; }
    QString mensagem() const { return m_mensagem; }
    QString usuario() const;
    bool conferindo() const { return m_conferindo; }

    Q_INVOKABLE void responder(const QString &senha);
    Q_INVOKABLE void cancelar();

    // Para os testes: escolhe quem autentica (o próprio usuário, se puder).
    static int escolherIdentidade(const QStringList &usuarios, const QString &eu);

signals:
    void pedidoChanged();
    void conferindoChanged();
    void senhaErrada();

public slots:
    void initiateAuthentication(const QString &actionId, const QString &message, const QString &iconName,
                                const PolkitQt1::Details &details, const QString &cookie,
                                const PolkitQt1::Identity::List &identities, PolkitQt1::Agent::AsyncResult *result) override;
    bool initiateAuthenticationFinish() override;
    void cancelAuthentication() override;

private:
    void iniciarSessao();
    void encerrar();

    bool m_registrado = false;
    QString m_mensagem;
    QString m_cookie;
    PolkitQt1::Identity m_identidade;
    PolkitQt1::Agent::AsyncResult *m_resultado = nullptr;
    QPointer<PolkitQt1::Agent::Session> m_sessao;
    QString m_senhaPendente;
    bool m_aguardando = false;
    bool m_conferindo = false;
};
