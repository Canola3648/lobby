#include "focusengine.h"
#include "focusablearea.h"

#include <QQmlEngine>
#include <QQuickItem>
#include <limits>

namespace {
QRectF sceneRect(const QQuickItem *item)
{
    return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
}

bool descendsFrom(const QQuickItem *item, const QQuickItem *ancestor)
{
    for (auto *p = item; p; p = p->parentItem())
        if (p == ancestor)
            return true;
    return false;
}

// Pontuação de um candidato na direção pedida; menor é melhor, <0 = fora.
// Para os lados, só vale quem está na mesma "faixa"; para cima/baixo,
// itens na mesma faixa (que se sobrepõem no eixo perpendicular) sempre
// ganham dos de fora dela. Dentro disso, distância no eixo principal +
// 2x o desalinhamento no eixo perpendicular.
double score(const QRectF &from, const QRectF &to, Input::Action dir)
{
    const QPointF cFrom = from.center(), cTo = to.center();
    double primary = 0, perpendicular = 0;
    switch (dir) {
    case Input::Right:
        if (cTo.x() <= cFrom.x() + 0.5) return -1;
        primary = std::max(0.0, to.left() - from.right());
        perpendicular = std::max({0.0, to.top() - from.bottom(), from.top() - to.bottom()});
        break;
    case Input::Left:
        if (cTo.x() >= cFrom.x() - 0.5) return -1;
        primary = std::max(0.0, from.left() - to.right());
        perpendicular = std::max({0.0, to.top() - from.bottom(), from.top() - to.bottom()});
        break;
    case Input::Down:
        if (cTo.y() <= cFrom.y() + 0.5) return -1;
        primary = std::max(0.0, to.top() - from.bottom());
        perpendicular = std::max({0.0, to.left() - from.right(), from.left() - to.right()});
        break;
    case Input::Up:
        if (cTo.y() >= cFrom.y() - 0.5) return -1;
        primary = std::max(0.0, from.top() - to.bottom());
        perpendicular = std::max({0.0, to.left() - from.right(), from.left() - to.right()});
        break;
    default:
        return -1;
    }
    // Desempate pelo centro, para preferir o item mais alinhado.
    const bool horizontal = dir == Input::Right || dir == Input::Left;
    const double centerDeviation = horizontal ? std::abs(cTo.y() - cFrom.y()) : std::abs(cTo.x() - cFrom.x());
    // Para os lados, só dentro da faixa (não pula para a linha de cima/baixo).
    if (horizontal && perpendicular > 0)
        return -1;
    const double outOfRange = perpendicular > 0 ? 1e6 : 0;
    return outOfRange + primary + 2.0 * perpendicular + 0.01 * centerDeviation;
}
} // namespace

FocusEngine::FocusEngine(QObject *parent)
    : QObject(parent)
{
    connect(Input::instance(), &Input::actionFired, this, &FocusEngine::onTrigger);
}

FocusEngine *FocusEngine::instance()
{
    static FocusEngine *single = new FocusEngine(Input::instance());
    return single;
}

FocusEngine *FocusEngine::create(QQmlEngine *, QJSEngine *)
{
    auto *m = instance();
    QJSEngine::setObjectOwnership(m, QJSEngine::CppOwnership);
    return m;
}

void FocusEngine::setScope(QQuickItem *scope)
{
    if (scope == m_scope)
        return;
    m_scope = scope;
    emit scopeChanged();
    if (m_scope && (!m_current || !descendsFrom(m_current, m_scope)))
        selectInitial();
}

void FocusEngine::select(FocusableArea *area)
{
    if (area == m_current)
        return;
    if (m_current)
        m_current->setSelected(false);
    m_current = area;
    if (m_current)
        m_current->setSelected(true);
    emit currentChanged();
}

QList<FocusableArea *> FocusEngine::candidates() const
{
    QList<FocusableArea *> list;
    for (auto *a : m_areas) {
        if (!a->reachable())
            continue;
        if (m_scope && !descendsFrom(a, m_scope))
            continue;
        if (m_current && a->window() != m_current->window())
            continue;
        list.append(a);
    }
    return list;
}

bool FocusEngine::moveFocus(Input::Action direction)
{
    if (!m_current || !m_current->reachable()) {
        selectInitial();
        return m_current != nullptr;
    }
    if (m_current->sideCapture() && (direction == Input::Left || direction == Input::Right)) {
        emit m_current->side(direction == Input::Right ? 1 : -1);
        return true;
    }
    if (FocusableArea *fixed = m_current->fixedNeighbor(direction); fixed && fixed->reachable()) {
        select(fixed);
        return true;
    }
    const QRectF from = sceneRect(m_current);
    FocusableArea *best = nullptr;
    double bestScore = std::numeric_limits<double>::max();
    for (auto *a : candidates()) {
        if (a == m_current)
            continue;
        const double note = score(from, sceneRect(a), direction);
        if (note >= 0 && note < bestScore) {
            bestScore = note;
            best = a;
        }
    }
    if (!best) {
        emit hitEdge(direction);
        return false;
    }
    select(best);
    return true;
}

void FocusEngine::confirm()
{
    if (m_current && m_current->reachable())
        emit m_current->confirmed();
}

void FocusEngine::selectInitial()
{
    FocusableArea *chosen = nullptr;
    QPointF best;
    for (auto *a : candidates()) {
        if (a->initial()) {
            chosen = a;
            break;
        }
        const QPointF p = sceneRect(a).topLeft();
        if (!chosen || p.y() < best.y() || (p.y() == best.y() && p.x() < best.x())) {
            chosen = a;
            best = p;
        }
    }
    select(chosen);
}

void FocusEngine::registerItem(FocusableArea *area)
{
    if (!m_areas.contains(area))
        m_areas.append(area);
    if (area->initial() && !m_current && area->reachable())
        select(area);
}

void FocusEngine::unregister(FocusableArea *area)
{
    m_areas.removeAll(area);
    if (m_current == area) {
        m_current = nullptr;
        emit currentChanged();
    }
}

void FocusEngine::isEnabledChangedFor(FocusableArea *area)
{
    if (area == m_current && !area->isEnabled())
        selectInitial();
}

void FocusEngine::onTrigger(Input::Action action)
{
    switch (action) {
    case Input::Up:
    case Input::Down:
    case Input::Left:
    case Input::Right:
        moveFocus(action);
        break;
    case Input::Confirm:
        confirm();
        break;
    default:
        break;
    }
}
