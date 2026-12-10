// Accounts: make the user an administrator (with the root password, once) and
// change the password. Runs su/passwd in a pseudo-terminal and answers the
// password prompts, without saving anything to disk.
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

    // Result in finished("administrator", ok, message).
    Q_INVOKABLE void makeAdmin(const QString &rootPassword);
    // Result in finished("password", ok, message).
    Q_INVOKABLE void changePassword(const QString &current, const QString &newOne);

    // For tests: runs any program answering the prompts with the passwords.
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
