// AreaFocavel: qualquer coisa que o cursor de seleção pode alcançar.
// Telas e componentes colocam uma AreaFocavel por item navegável; o
// MotorFoco escolhe o vizinho pela posição na tela.
#pragma once

#include <QPointer>
#include <QQuickItem>

class AreaFocavel : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool selecionado READ selecionado NOTIFY selecionadoChanged)
    Q_PROPERTY(bool habilitado READ habilitado WRITE setHabilitado NOTIFY habilitadoChanged)
    // Recebe a seleção quando a tela abre (ou quando nada está selecionado).
    Q_PROPERTY(bool inicial MEMBER m_inicial NOTIFY inicialChanged)
    // Quando true, Esquerda/Direita não movem a seleção: viram o sinal
    // "lado" (ex.: barra de volume ou brilho).
    Q_PROPERTY(bool capturaLados MEMBER m_capturaLados NOTIFY capturaLadosChanged)
    // Vizinhos fixos, quando a posição na tela não basta (ex.: voltar ao
    // último jogo selecionado ao subir dos atalhos).
    Q_PROPERTY(AreaFocavel *cima READ cima WRITE setCima NOTIFY vizinhosChanged)
    Q_PROPERTY(AreaFocavel *baixo READ baixo WRITE setBaixo NOTIFY vizinhosChanged)
    Q_PROPERTY(AreaFocavel *esquerda READ esquerda WRITE setEsquerda NOTIFY vizinhosChanged)
    Q_PROPERTY(AreaFocavel *direita READ direita WRITE setDireita NOTIFY vizinhosChanged)

public:
    explicit AreaFocavel(QQuickItem *parent = nullptr);
    ~AreaFocavel() override;

    bool selecionado() const { return m_selecionado; }
    bool habilitado() const { return m_habilitado; }
    void setHabilitado(bool habilitado);
    bool inicial() const { return m_inicial; }
    bool capturaLados() const { return m_capturaLados; }

    // Uso interno do MotorFoco.
    void definirSelecionado(bool selecionado);
    bool alcancavel() const;
    AreaFocavel *cima() const { return m_cima; }
    void setCima(AreaFocavel *a) { if (m_cima != a) { m_cima = a; emit vizinhosChanged(); } }
    AreaFocavel *baixo() const { return m_baixo; }
    void setBaixo(AreaFocavel *a) { if (m_baixo != a) { m_baixo = a; emit vizinhosChanged(); } }
    AreaFocavel *esquerda() const { return m_esquerda; }
    void setEsquerda(AreaFocavel *a) { if (m_esquerda != a) { m_esquerda = a; emit vizinhosChanged(); } }
    AreaFocavel *direita() const { return m_direita; }
    void setDireita(AreaFocavel *a) { if (m_direita != a) { m_direita = a; emit vizinhosChanged(); } }
    AreaFocavel *vizinhoFixo(int direcao) const;

signals:
    void selecionadoChanged();
    void habilitadoChanged();
    void inicialChanged();
    void capturaLadosChanged();
    // -1 = esquerda, +1 = direita (só com capturaLados).
    void lado(int direcao);
    void vizinhosChanged();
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
    bool m_capturaLados = false;
    QPointer<AreaFocavel> m_cima, m_baixo, m_esquerda, m_direita;
};
