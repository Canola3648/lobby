// Remote keyboard: other Lobby programs (the browser) ask the shell for text
// over the session D-Bus, and the shell shows its own virtual keyboard on top
// of them. Service org.lblaunch.Shell, object /Keyboard, interface
// org.lblaunch.Keyboard, method RequestText(prompt, text, password) -> text.
// Cancelling returns the error org.lblaunch.Keyboard.Cancelled.
#pragma once

#include <QDBusContext>
#include <QDBusMessage>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class RemoteKeyboard : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.lblaunch.Keyboard")

    Q_PROPERTY(bool asking READ asking NOTIFY askingChanged)

public:
    explicit RemoteKeyboard(QObject *parent);
    static RemoteKeyboard *instance();
    static RemoteKeyboard *create(QQmlEngine *, QJSEngine *);

    // Publishes on the session D-Bus (only in the real shell, not in the
    // tests).
    bool registerService();
    bool asking() const { return m_asking; }

    Q_INVOKABLE void reply(const QString &caption);
    Q_INVOKABLE void cancel();

public slots:
    Q_SCRIPTABLE QString RequestText(const QString &question, const QString &caption, bool password);

signals:
    void currentRequest(const QString &question, const QString &caption, bool password);
    void askingChanged();

private:
    QDBusMessage m_pending;
    bool m_asking = false;
};
