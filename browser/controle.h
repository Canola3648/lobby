// Controle do navegador: lê o controle pelo SDL (cada processo lê o seu) e
// vira um cursor na tela. Analógico esquerdo ou direcional movem o cursor,
// A clica, analógico direito rola. Os cliques e a rolagem viram eventos de
// mouse de verdade na janela, para a página não saber a diferença.
#pragma once

#include <QHash>
#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVariantMap>

class QQuickWindow;
struct _SDL_GameController;

class Controle : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QPointF cursor READ cursor NOTIFY cursorChanged)
    // O cursor some quando o mouse de verdade é usado e volta ao mexer o controle.
    Q_PROPERTY(bool cursorVisivel READ cursorVisivel NOTIFY cursorChanged)
    Q_PROPERTY(bool conectado READ conectado NOTIFY conectadoChanged)
    // Rótulos dos botões do último controle usado: { confirmar, voltar, cima, esquerda, mais, l, r }.
    Q_PROPERTY(QVariantMap rotulos READ rotulos NOTIFY conectadoChanged)
    // Com o teclado do shell aberto, o controle não mexe no navegador.
    Q_PROPERTY(bool pausado READ pausado WRITE setPausado NOTIFY pausadoChanged)
    // Menu aberto: o cursor para; direcional/analógico viram "acima"/"abaixo"
    // e o confirmar não clica na página.
    Q_PROPERTY(bool modoMenu READ modoMenu WRITE setModoMenu NOTIFY modoMenuChanged)
    // Lista da página aberta (<select>): direcional/analógico viram as setas,
    // confirmar vira Enter e voltar vira Esc (os dois fecham a lista).
    Q_PROPERTY(bool modoLista READ modoLista WRITE setModoLista NOTIFY modoListaChanged)

public:
    explicit Controle(QObject *parent = nullptr);
    ~Controle() override;

    void setJanela(QQuickWindow *janela);
    QPointF cursor() const { return m_cursor; }
    bool cursorVisivel() const { return m_cursorVisivel; }
    bool conectado() const { return !m_controles.isEmpty(); }
    QVariantMap rotulos() const;
    bool pausado() const { return m_pausado; }
    void setPausado(bool p);
    bool modoMenu() const { return m_menu; }
    void setModoMenu(bool m);
    bool modoLista() const { return m_lista; }
    void setModoLista(bool l);

    Q_INVOKABLE void clicar();
    Q_INVOKABLE void rolar(qreal dx, qreal dy);
    // Desenvolvimento: LBLAUNCH_NAV_ROTEIRO (ver controle.cpp).
    void roteiro(const QString &texto);

signals:
    // "confirmar", "voltar", "l", "r", "mais", "cima" (botão de cima), "esquerda" (botão da esquerda);
    // no modo menu também "acima" e "abaixo" (direcional ou analógico).
    void botao(const QString &nome);
    void cursorChanged();
    void conectadoChanged();
    void pausadoChanged();
    void modoMenuChanged();
    void modoListaChanged();
    // Clicou com o controle (para ver se caiu num campo de texto).
    void clicou();

protected:
    bool eventFilter(QObject *obj, QEvent *evento) override;

private:
    void ler();
    // Botão pela posição ("confirmar", "voltar", ...), do controle ou do roteiro.
    void apertar(const QString &nome);
    // Confirma à direita (padrão Nintendo ou layout forçado em Controles)?
    bool confirmaADireita(int instancia) const;
    void zerarEixos();
    void tecla(int codigo);
    void passo();
    void moverPara(QPointF p);

    QQuickWindow *m_janela = nullptr;
    QHash<int, _SDL_GameController *> m_controles;
    enum Familia { Generico, Xbox, PlayStation, Nintendo };
    QHash<int, Familia> m_familias;
    int m_ultimo = -1; // controle que fez o último comando
    int m_layoutForcado = 0; // 0 automático, 1 confirma embaixo, 2 confirma à direita (controles/layout)
    QTimer m_leitura;
    QPointF m_cursor;
    bool m_cursorVisivel = false;
    bool m_pausado = false;
    bool m_menu = false;
    bool m_lista = false;
    int m_direcaoMenu = 0;
    qint64 m_proximaRepeticao = 0;
    // Eixos (-1..1) e direcional.
    qreal m_ex = 0, m_ey = 0, m_rx = 0, m_ry = 0;
    int m_dx = 0, m_dy = 0;
    bool m_sintetico = false;
};

// Pede texto ao shell (teclado virtual do Lobby) pelo D-Bus da sessão.
class TecladoShell : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool aberto READ aberto NOTIFY abertoChanged)
public:
    using QObject::QObject;
    bool aberto() const { return m_aberto; }
    // false se o shell não estiver rodando (navegador aberto fora do Lobby).
    Q_INVOKABLE bool pedir(const QString &pergunta, const QString &texto, bool senha);
signals:
    void respondido(const QString &texto);
    void cancelado();
    void abertoChanged();
private:
    bool m_aberto = false;
};
