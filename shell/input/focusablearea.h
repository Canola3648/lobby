// AreaFocavel: qualquer coisa que o cursor de seleção pode alcançar.
// Telas e componentes colocam uma AreaFocavel por item navegável; o
// MotorFoco escolhe o vizinho pela posição na tela.
#pragma once

#include <QPointer>
#include <QQuickItem>

class FocusableArea : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool selected READ selected NOTIFY selectedChanged)
    Q_PROPERTY(bool isEnabled READ isEnabled WRITE setIsEnabled NOTIFY isEnabledChanged)
    // Recebe a seleção quando a tela abre (ou quando nada está selecionado).
    Q_PROPERTY(bool initial MEMBER m_initial NOTIFY initialChanged)
    // Quando true, Esquerda/Direita não movem a seleção: viram o sinal
    // "lado" (ex.: barra de volume ou brilho).
    Q_PROPERTY(bool sideCapture MEMBER m_sideCapture NOTIFY sideCaptureChanged)
    // Vizinhos fixos, quando a posição na tela não basta (ex.: voltar ao
    // último jogo selecionado ao subir dos atalhos).
    Q_PROPERTY(FocusableArea *up READ up WRITE setUp NOTIFY neighborsChanged)
    Q_PROPERTY(FocusableArea *down READ down WRITE setDown NOTIFY neighborsChanged)
    Q_PROPERTY(FocusableArea *leftArea READ leftArea WRITE setLeftArea NOTIFY neighborsChanged)
    Q_PROPERTY(FocusableArea *rightArea READ rightArea WRITE setRightArea NOTIFY neighborsChanged)

public:
    explicit FocusableArea(QQuickItem *parent = nullptr);
    ~FocusableArea() override;

    bool selected() const { return m_selected; }
    bool isEnabled() const { return m_isEnabled; }
    void setIsEnabled(bool isEnabled);
    bool initial() const { return m_initial; }
    bool sideCapture() const { return m_sideCapture; }

    // Uso interno do MotorFoco.
    void setSelected(bool selected);
    bool reachable() const;
    FocusableArea *up() const { return m_up; }
    void setUp(FocusableArea *a) { if (m_up != a) { m_up = a; emit neighborsChanged(); } }
    FocusableArea *down() const { return m_down; }
    void setDown(FocusableArea *a) { if (m_down != a) { m_down = a; emit neighborsChanged(); } }
    FocusableArea *leftArea() const { return m_leftArea; }
    void setLeftArea(FocusableArea *a) { if (m_leftArea != a) { m_leftArea = a; emit neighborsChanged(); } }
    FocusableArea *rightArea() const { return m_rightArea; }
    void setRightArea(FocusableArea *a) { if (m_rightArea != a) { m_rightArea = a; emit neighborsChanged(); } }
    FocusableArea *fixedNeighbor(int direction) const;

signals:
    void selectedChanged();
    void isEnabledChanged();
    void initialChanged();
    void sideCaptureChanged();
    // -1 = esquerda, +1 = direita (só com capturaLados).
    void side(int direction);
    void neighborsChanged();
    void confirmed();

protected:
    void componentComplete() override;
    void hoverEnterEvent(QHoverEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    bool m_selected = false;
    bool m_isEnabled = true;
    bool m_initial = false;
    bool m_sideCapture = false;
    QPointer<FocusableArea> m_up, m_down, m_leftArea, m_rightArea;
};
