// Contas: tornar o usuário administrador (com a senha do root, uma vez) e
// trocar a senha. Roda su/passwd num pseudoterminal e responde às perguntas
// de senha, sem guardar nada em disco.
#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QSocketNotifier;

class Contas : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool ocupado READ ocupado NOTIFY ocupadoChanged)

public:
    explicit Contas(QObject *parent);
    ~Contas() override;
    static Contas *instancia();
    static Contas *create(QQmlEngine *, QJSEngine *);

    bool ocupado() const { return m_pid > 0; }

    // Resultado em terminou("administrador", ok, mensagem).
    Q_INVOKABLE void tornarAdministrador(const QString &senhaRoot);
    // Resultado em terminou("senha", ok, mensagem).
    Q_INVOKABLE void trocarSenha(const QString &atual, const QString &nova);

    // Para testes: roda qualquer programa respondendo às perguntas com as senhas.
    void executar(const QString &operacao, const QStringList &comando, const QStringList &senhas);

signals:
    void terminou(const QString &operacao, bool ok, const QString &mensagem);
    void ocupadoChanged();

private:
    void ler();
    void finalizar(bool forcado);
    QString traduzirErro() const;

    QString m_operacao;
    QStringList m_senhas;
    QByteArray m_saida;
    int m_mestre = -1;
    int m_pid = -1;
    bool m_semResposta = false;
    QSocketNotifier *m_notificador = nullptr;
    QTimer m_limite;
};
