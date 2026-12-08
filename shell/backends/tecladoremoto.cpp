#include "tecladoremoto.h"

#include <QDBusConnection>
#include <QJSEngine>

TecladoRemoto::TecladoRemoto(QObject *parent)
    : QObject(parent)
{
}

TecladoRemoto *TecladoRemoto::instancia()
{
    static TecladoRemoto *unico = new TecladoRemoto(nullptr);
    return unico;
}

TecladoRemoto *TecladoRemoto::create(QQmlEngine *, QJSEngine *)
{
    auto *t = instancia();
    QJSEngine::setObjectOwnership(t, QJSEngine::CppOwnership);
    return t;
}

bool TecladoRemoto::registrar()
{
    QDBusConnection sessao = QDBusConnection::sessionBus();
    if (!sessao.isConnected())
        return false;
    return sessao.registerObject(QStringLiteral("/Teclado"), this, QDBusConnection::ExportScriptableSlots)
        && sessao.registerService(QStringLiteral("org.lblaunch.Shell"));
}

QString TecladoRemoto::PedirTexto(const QString &pergunta, const QString &texto, bool senha)
{
    if (!calledFromDBus())
        return {};
    if (m_pedindo) {
        sendErrorReply(QStringLiteral("org.lblaunch.Teclado.Ocupado"), QStringLiteral("O teclado já está aberto."));
        return {};
    }
    setDelayedReply(true);
    m_pendente = message();
    m_pedindo = true;
    emit pedindoChanged();
    emit pedido(pergunta, texto, senha);
    return {};
}

void TecladoRemoto::responder(const QString &texto)
{
    if (!m_pedindo)
        return;
    m_pedindo = false;
    QDBusConnection::sessionBus().send(m_pendente.createReply(texto));
    emit pedindoChanged();
}

void TecladoRemoto::cancelar()
{
    if (!m_pedindo)
        return;
    m_pedindo = false;
    QDBusConnection::sessionBus().send(m_pendente.createErrorReply(QStringLiteral("org.lblaunch.Teclado.Cancelado"), QStringLiteral("Cancelado.")));
    emit pedindoChanged();
}
