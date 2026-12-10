#include "remotekeyboard.h"
#include "i18n.h"

#include <QDBusConnection>
#include <QJSEngine>

RemoteKeyboard::RemoteKeyboard(QObject *parent)
    : QObject(parent)
{
}

RemoteKeyboard *RemoteKeyboard::instance()
{
    static RemoteKeyboard *single = new RemoteKeyboard(nullptr);
    return single;
}

RemoteKeyboard *RemoteKeyboard::create(QQmlEngine *, QJSEngine *)
{
    auto *t = instance();
    QJSEngine::setObjectOwnership(t, QJSEngine::CppOwnership);
    return t;
}

bool RemoteKeyboard::registerService()
{
    QDBusConnection session = QDBusConnection::sessionBus();
    if (!session.isConnected())
        return false;
    return session.registerObject(QStringLiteral("/Keyboard"), this, QDBusConnection::ExportScriptableSlots)
        && session.registerService(QStringLiteral("org.lblaunch.Shell"));
}

QString RemoteKeyboard::RequestText(const QString &question, const QString &caption, bool password)
{
    if (!calledFromDBus())
        return {};
    if (m_asking) {
        sendErrorReply(QStringLiteral("org.lblaunch.Keyboard.Busy"), trUi("The keyboard is already open."));
        return {};
    }
    setDelayedReply(true);
    m_pending = message();
    m_asking = true;
    emit askingChanged();
    emit currentRequest(question, caption, password);
    return {};
}

void RemoteKeyboard::reply(const QString &caption)
{
    if (!m_asking)
        return;
    m_asking = false;
    QDBusConnection::sessionBus().send(m_pending.createReply(caption));
    emit askingChanged();
}

void RemoteKeyboard::cancel()
{
    if (!m_asking)
        return;
    m_asking = false;
    QDBusConnection::sessionBus().send(m_pending.createErrorReply(QStringLiteral("org.lblaunch.Keyboard.Cancelled"), QStringLiteral("Cancelled.")));
    emit askingChanged();
}
