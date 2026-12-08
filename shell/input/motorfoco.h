// MotorFoco: guarda o item selecionado e move a seleção pela posição na tela
// (navegação espacial), como no console. Recebe as ações da Entrada.
#pragma once

#include <QList>
#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

#include "entrada.h"

class AreaFocavel;
class QQuickItem;
class QQmlEngine;
class QJSEngine;

class MotorFoco : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(AreaFocavel *atual READ atual NOTIFY atualChanged)
    // Limita a navegação a um pedaço da tela (ex.: um diálogo aberto).
    Q_PROPERTY(QQuickItem *escopo READ escopo WRITE setEscopo NOTIFY escopoChanged)

public:
    // Sem construtor padrão: assim o QML usa create() e compartilha a instância do C++.
    explicit MotorFoco(QObject *parent);

    static MotorFoco *instancia();
    static MotorFoco *create(QQmlEngine *, QJSEngine *);

    AreaFocavel *atual() const { return m_atual; }
    QQuickItem *escopo() const { return m_escopo; }
    void setEscopo(QQuickItem *escopo);

    Q_INVOKABLE void selecionar(AreaFocavel *area);
    // Move na direção (Cima/Baixo/Esquerda/Direita). Falso se não há vizinho.
    Q_INVOKABLE bool mover(Entrada::Acao direcao);
    Q_INVOKABLE void confirmar();
    // Seleciona a área marcada como inicial (ou a primeira, de cima para baixo).
    Q_INVOKABLE void selecionarInicial();

    void registrar(AreaFocavel *area);
    void remover(AreaFocavel *area);
    void habilitadoMudou(AreaFocavel *area);

signals:
    void atualChanged();
    void escopoChanged();
    // A seleção tentou sair da borda (útil para tocar um som ou rolar).
    void bateuNaBorda(Entrada::Acao direcao);

private:
    void aoAcionar(Entrada::Acao acao);
    QList<AreaFocavel *> candidatas() const;

    QList<AreaFocavel *> m_areas;
    QPointer<AreaFocavel> m_atual;
    QPointer<QQuickItem> m_escopo;
};
