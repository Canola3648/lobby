// PolkitAgent: Lobby itself is the polkit authentication agent. When something
// protected is requested (time zone, device nickname, creating a user, updating
// the system...), polkit calls this agent and Main shows the password card
// (PasswordCard). Wrong password: the card shakes and asks again.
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
    // Who has to type the password (login).
    Q_PROPERTY(QString user READ user NOTIFY currentRequestChanged)
    // true while the password is being checked.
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

    // For the tests: chooses who authenticates (the user themselves, if
    // possible).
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
