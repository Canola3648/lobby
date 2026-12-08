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

class TecladoRemoto : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.lblaunch.Teclado")

    Q_PROPERTY(bool pedindo READ pedindo NOTIFY pedindoChanged)

public:
    explicit TecladoRemoto(QObject *parent);
    static TecladoRemoto *instancia();
    static TecladoRemoto *create(QQmlEngine *, QJSEngine *);

    // Publica no D-Bus da sessão (só no shell de verdade, não nos testes).
    bool registrar();
    bool pedindo() const { return m_pedindo; }

    Q_INVOKABLE void responder(const QString &texto);
    Q_INVOKABLE void cancelar();

public slots:
    Q_SCRIPTABLE QString PedirTexto(const QString &pergunta, const QString &texto, bool senha);

signals:
    void pedido(const QString &pergunta, const QString &texto, bool senha);
    void pedindoChanged();

private:
    QDBusMessage m_pendente;
    bool m_pedindo = false;
};
