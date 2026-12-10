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

class Accounts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Accounts(QObject *parent);
    ~Accounts() override;
    static Accounts *instance();
    static Accounts *create(QQmlEngine *, QJSEngine *);

    bool busy() const { return m_pid > 0; }

    // Resultado em terminou("administrador", ok, mensagem).
    Q_INVOKABLE void makeAdmin(const QString &rootPassword);
    // Resultado em terminou("senha", ok, mensagem).
    Q_INVOKABLE void changePassword(const QString &current, const QString &newOne);

    // Para testes: roda qualquer programa respondendo às perguntas com as senhas.
    void run(const QString &operation, const QStringList &command, const QStringList &passwords);

signals:
    void ended(const QString &operation, bool ok, const QString &message);
    void busyChanged();

private:
    void read();
    void finish(bool forced);
    QString translateError() const;

    QString m_operation;
    QStringList m_passwords;
    QByteArray m_output;
    int m_master = -1;
    int m_pid = -1;
    bool m_noReply = false;
    QSocketNotifier *m_notifier = nullptr;
    QTimer m_limit;
};
