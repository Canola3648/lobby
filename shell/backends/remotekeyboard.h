// Teclado remoto: outros programas do Lobby (o navegador) pedem texto ao
// shell pelo D-Bus da sessão, e o shell mostra o próprio teclado virtual por
// cima deles. Serviço org.lblaunch.Shell, objeto /Teclado, interface
// org.lblaunch.Teclado, método PedirTexto(pergunta, texto, senha) -> texto.
// Cancelar devolve o erro org.lblaunch.Teclado.Cancelado.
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

    // Publica no D-Bus da sessão (só no shell de verdade, não nos testes).
    bool registerItem();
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
