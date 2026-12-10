// MotorFoco: guarda o item selecionado e move a seleção pela posição na tela
// (navegação espacial), como no console. Recebe as ações da Entrada.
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
    // Limita a navegação a um pedaço da tela (ex.: um diálogo aberto).
    Q_PROPERTY(QQuickItem *scope READ scope WRITE setScope NOTIFY scopeChanged)

public:
    // Sem construtor padrão: assim o QML usa create() e compartilha a instância do C++.
    explicit FocusEngine(QObject *parent);

    static FocusEngine *instance();
    static FocusEngine *create(QQmlEngine *, QJSEngine *);

    FocusableArea *current() const { return m_current; }
    QQuickItem *scope() const { return m_scope; }
    void setScope(QQuickItem *scope);

    Q_INVOKABLE void select(FocusableArea *area);
    // Move na direção (Cima/Baixo/Esquerda/Direita). Falso se não há vizinho.
    Q_INVOKABLE bool moveFocus(Input::Action direction);
    Q_INVOKABLE void confirm();
    // Seleciona a área marcada como inicial (ou a primeira, de cima para baixo).
    Q_INVOKABLE void selectInitial();

    void registerItem(FocusableArea *area);
    void unregister(FocusableArea *area);
    void isEnabledChangedFor(FocusableArea *area);

signals:
    void currentChanged();
    void scopeChanged();
    // A seleção tentou sair da borda (útil para tocar um som ou rolar).
    void hitEdge(Input::Action direction);

private:
    void onTrigger(Input::Action action);
    QList<FocusableArea *> candidates() const;

    QList<FocusableArea *> m_areas;
    QPointer<FocusableArea> m_current;
    QPointer<QQuickItem> m_scope;
};
