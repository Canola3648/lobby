// FocusEngine: keeps the selected item and moves the selection by position on
// the screen (spatial navigation), as on a console. Receives the actions from
// Input.
#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

#include "input.h"

class FocusableArea;
class QQuickItem;
class QQmlEngine;
class QJSEngine;

class FocusEngine : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(FocusableArea *current READ current NOTIFY currentChanged)
    // Limits navigation to a part of the screen (e.g. an open dialog).
    Q_PROPERTY(QQuickItem *scope READ scope WRITE setScope NOTIFY scopeChanged)

public:
    // No default constructor: this way QML uses create() and shares the C++ instance.
    explicit FocusEngine(QObject *parent);

    static FocusEngine *instance();
    static FocusEngine *create(QQmlEngine *, QJSEngine *);

    FocusableArea *current() const { return m_current; }
    QQuickItem *scope() const { return m_scope; }
    void setScope(QQuickItem *scope);

    Q_INVOKABLE void select(FocusableArea *area);
    // Moves in the direction (Up/Down/Left/Right). False if there is no
    // neighbor.
    Q_INVOKABLE bool moveFocus(Input::Action direction);
    Q_INVOKABLE void confirm();
    // Selects the area marked as initial (or the first one, from top to bottom).
    Q_INVOKABLE void selectInitial();

    void registerItem(FocusableArea *area);
    void unregister(FocusableArea *area);
    void isEnabledChangedFor(FocusableArea *area);

signals:
    void currentChanged();
    void scopeChanged();
    // The selection tried to go past the edge (useful to play a sound or
    // scroll).
    void hitEdge(Input::Action direction);

private:
    void onTrigger(Input::Action action);
    QList<FocusableArea *> candidates() const;

    QList<FocusableArea *> m_areas;
    QPointer<FocusableArea> m_current;
    QPointer<QQuickItem> m_scope;
};
