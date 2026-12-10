#include "focusablearea.h"
#include "input.h"
#include "focusengine.h"

FocusableArea::FocusableArea(QQuickItem *parent)
    : QQuickItem(parent)
{
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::LeftButton);
}

FocusableArea::~FocusableArea()
{
    FocusEngine::instance()->unregister(this);
}

void FocusableArea::componentComplete()
{
    QQuickItem::componentComplete();
    FocusEngine::instance()->registerItem(this);
}

void FocusableArea::setIsEnabled(bool isEnabled)
{
    if (isEnabled == m_isEnabled)
        return;
    m_isEnabled = isEnabled;
    emit isEnabledChanged();
    FocusEngine::instance()->isEnabledChangedFor(this);
}

void FocusableArea::setSelected(bool selected)
{
    if (selected == m_selected)
        return;
    m_selected = selected;
    emit selectedChanged();
}

bool FocusableArea::reachable() const
{
    return m_isEnabled && isVisible() && window() && width() > 0 && height() > 0;
}

namespace {
// Último movimento real do mouse já usado para selecionar por cima.
quint64 usedMovement = 0;

bool mouseMoved()
{
    const quint64 current = Input::instance()->mouseMovements();
    if (current == usedMovement)
        return false;
    usedMovement = current;
    return true;
}
} // namespace

// Mouse: passar por cima seleciona, clique confirma.
void FocusableArea::hoverEnterEvent(QHoverEvent *event)
{
    if (!m_selected && reachable() && mouseMoved())
        FocusEngine::instance()->select(this);
    QQuickItem::hoverEnterEvent(event);
}

void FocusableArea::hoverMoveEvent(QHoverEvent *event)
{
    if (!m_selected && reachable() && mouseMoved())
        FocusEngine::instance()->select(this);
    QQuickItem::hoverMoveEvent(event);
}

void FocusableArea::mousePressEvent(QMouseEvent *event)
{
    event->setAccepted(reachable());
}

void FocusableArea::mouseReleaseEvent(QMouseEvent *event)
{
    if (reachable() && contains(event->position())) {
        FocusEngine::instance()->select(this);
        emit confirmed();
    }
}

FocusableArea *FocusableArea::fixedNeighbor(int direction) const
{
    switch (direction) {
    case Input::Up: return m_up;
    case Input::Down: return m_down;
    case Input::Left: return m_leftArea;
    case Input::Right: return m_rightArea;
    default: return nullptr;
    }
}
