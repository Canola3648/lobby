#include "areafocavel.h"
#include "entrada.h"
#include "motorfoco.h"

AreaFocavel::AreaFocavel(QQuickItem *parent)
    : QQuickItem(parent)
{
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
}

AreaFocavel::~AreaFocavel()
{
    MotorFoco::instancia()->remover(this);
}

void AreaFocavel::componentComplete()
{
    QQuickItem::componentComplete();
    MotorFoco::instancia()->registrar(this);
}

void AreaFocavel::setHabilitado(bool habilitado)
{
    if (habilitado == m_habilitado)
        return;
    m_habilitado = habilitado;
    emit habilitadoChanged();
    MotorFoco::instancia()->habilitadoMudou(this);
}

void AreaFocavel::definirSelecionado(bool selecionado)
{
    if (selecionado == m_selecionado)
        return;
    m_selecionado = selecionado;
    emit selecionadoChanged();
}

bool AreaFocavel::alcancavel() const
{
    return m_habilitado && isVisible() && window() && width() > 0 && height() > 0;
}

namespace {
// Último movimento real do mouse já usado para selecionar por cima.
quint64 movimentoUsado = 0;

bool mouseMexeu()
{
    const quint64 atual = Entrada::instancia()->movimentosMouse();
    if (atual == movimentoUsado)
        return false;
    movimentoUsado = atual;
    return true;
}
} // namespace

// Mouse: passar por cima seleciona, clique confirma.
void AreaFocavel::hoverEnterEvent(QHoverEvent *evento)
{
    if (!m_selecionado && alcancavel() && mouseMexeu())
        MotorFoco::instancia()->selecionar(this);
    QQuickItem::hoverEnterEvent(evento);
}

void AreaFocavel::hoverMoveEvent(QHoverEvent *evento)
{
    if (!m_selecionado && alcancavel() && mouseMexeu())
        MotorFoco::instancia()->selecionar(this);
    QQuickItem::hoverMoveEvent(evento);
}

void AreaFocavel::mousePressEvent(QMouseEvent *evento)
{
    evento->setAccepted(alcancavel());
}

void AreaFocavel::mouseReleaseEvent(QMouseEvent *evento)
{
    if (alcancavel() && contains(evento->position())) {
        MotorFoco::instancia()->selecionar(this);
        emit confirmado();
    }
}

AreaFocavel *AreaFocavel::vizinhoFixo(int direcao) const
{
    switch (direcao) {
    case Entrada::Cima: return m_cima;
    case Entrada::Baixo: return m_baixo;
    case Entrada::Esquerda: return m_esquerda;
    case Entrada::Direita: return m_direita;
    default: return nullptr;
    }
}
