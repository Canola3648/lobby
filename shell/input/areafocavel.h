// AreaFocavel: qualquer coisa que o cursor de seleção pode alcançar.
// Telas e componentes colocam uma AreaFocavel por item navegável; o
// MotorFoco escolhe o vizinho pela posição na tela.
#pragma once

#include <QQuickItem>

class AreaFocavel : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool selecionado READ selecionado NOTIFY selecionadoChanged)
    Q_PROPERTY(bool habilitado READ habilitado WRITE setHabilitado NOTIFY habilitadoChanged)
    // Recebe a seleção quando a tela abre (ou quando nada está selecionado).
    Q_PROPERTY(bool inicial MEMBER m_inicial NOTIFY inicialChanged)

public:
    explicit AreaFocavel(QQuickItem *parent = nullptr);
    ~AreaFocavel() override;

    bool selecionado() const { return m_selecionado; }
    bool habilitado() const { return m_habilitado; }
    void setHabilitado(bool habilitado);
    bool inicial() const { return m_inicial; }

    // Uso interno do MotorFoco.
    void definirSelecionado(bool selecionado);
    bool alcancavel() const;

signals:
    void selecionadoChanged();
    void habilitadoChanged();
    void inicialChanged();
    void confirmado();

protected:
    void componentComplete() override;
    void hoverEnterEvent(QHoverEvent *evento) override;
    void hoverMoveEvent(QHoverEvent *evento) override;
    void mousePressEvent(QMouseEvent *evento) override;
    void mouseReleaseEvent(QMouseEvent *evento) override;

private:
    bool m_selecionado = false;
    bool m_habilitado = true;
    bool m_inicial = false;
};
