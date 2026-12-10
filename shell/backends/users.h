// Users: the device accounts (Settings > Users) through AccountsService.
// Creating and removing go through polkit (password card).
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <functional>

class QQmlEngine;
class QJSEngine;
class QDBusMessage;

class Users : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ login, nome, uid, administrador, eu }]
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged)
    Q_PROPERTY(bool isAvailable READ isAvailable CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Users(QObject *parent);
    static Users *instance();
    static Users *create(QQmlEngine *, QJSEngine *);

    QVariantList list() const { return m_list; }
    bool isAvailable() const { return m_isAvailable; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void create(const QString &login, const QString &name, const QString &password, bool admin);
    Q_INVOKABLE void removeUser(int uid, bool deleteFiles);
    // Valid Linux login (lowercase, digits, - and _; starts with a letter).
    Q_INVOKABLE static bool validLogin(const QString &login);

signals:
    void listChanged();
    void busyChanged();
    void done(bool ok, const QString &message);

private:
    void call(const QDBusMessage &msg, std::function<void(const QDBusMessage &)> success);
    void finish(bool ok, const QString &message);
    QVariantList m_list;
    bool m_isAvailable = false;
    bool m_busy = false;
};
