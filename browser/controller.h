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

class Controller : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QPointF cursor READ cursor NOTIFY cursorChanged)
    // O cursor some quando o mouse de verdade é usado e volta ao mexer o controle.
    Q_PROPERTY(bool showCursor READ showCursor NOTIFY cursorChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    // Rótulos dos botões do último controle usado: { confirmar, voltar, cima, esquerda, mais, l, r }.
    Q_PROPERTY(QVariantMap labels READ labels NOTIFY connectedChanged)
    // Com o teclado do shell aberto, o controle não mexe no navegador.
    Q_PROPERTY(bool isPaused READ isPaused WRITE setIsPaused NOTIFY isPausedChanged)
    // Menu aberto: o cursor para; direcional/analógico viram "acima"/"abaixo"
    // e o confirmar não clica na página.
    Q_PROPERTY(bool menuMode READ menuMode WRITE setMenuMode NOTIFY menuModeChanged)
    // Lista da página aberta (<select>): direcional/analógico viram as setas,
    // confirmar vira Enter e voltar vira Esc (os dois fecham a lista).
    Q_PROPERTY(bool listMode READ listMode WRITE setListMode NOTIFY listModeChanged)

public:
    explicit Controller(QObject *parent = nullptr);
    ~Controller() override;

    void setWindow(QQuickWindow *win);
    QPointF cursor() const { return m_cursor; }
    bool showCursor() const { return m_showCursor; }
    bool connected() const { return !m_controllers.isEmpty(); }
    QVariantMap labels() const;
    bool isPaused() const { return m_isPaused; }
    void setIsPaused(bool p);
    bool menuMode() const { return m_menu; }
    void setMenuMode(bool m);
    bool listMode() const { return m_list; }
    void setListMode(bool l);

    Q_INVOKABLE void click();
    Q_INVOKABLE void scroll(qreal dx, qreal dy);
    // Desenvolvimento: LBLAUNCH_NAV_SCRIPT (ver controle.cpp).
    void script(const QString &caption);

signals:
    // "confirmar", "voltar", "l", "r", "mais", "cima" (botão de cima), "esquerda" (botão da esquerda);
    // no modo menu também "acima" e "abaixo" (direcional ou analógico).
    void btn(const QString &name);
    void cursorChanged();
    void connectedChanged();
    void isPausedChanged();
    void menuModeChanged();
    void listModeChanged();
    // Clicou com o controle (para ver se caiu num campo de texto).
    void tapped();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void read();
    // Botão pela posição ("confirmar", "voltar", ...), do controle ou do roteiro.
    void press(const QString &name);
    // Confirma à direita (padrão Nintendo ou layout forçado em Controles)?
    bool confirmRight(int instance) const;
    void resetAxes();
    void key(int code);
    void step();
    void moveTo(QPointF p);

    QQuickWindow *m_win = nullptr;
    QHash<int, _SDL_GameController *> m_controllers;
    enum Family { Generic, Xbox, PlayStation, Nintendo };
    QHash<int, Family> m_families;
    int m_last = -1; // controle que fez o último comando
    int m_forcedLayout = 0; // 0 automático, 1 confirma embaixo, 2 confirma à direita (controles/layout)
    QTimer m_reading;
    QPointF m_cursor;
    bool m_showCursor = false;
    bool m_isPaused = false;
    bool m_menu = false;
    bool m_list = false;
    int m_menuDirection = 0;
    qint64 m_nextRepeat = 0;
    // Eixos (-1..1) e direcional.
    qreal m_ex = 0, m_ey = 0, m_rx = 0, m_ry = 0;
    int m_dx = 0, m_dy = 0;
    bool m_synthetic = false;
};

// Pede texto ao shell (teclado virtual do Lobby) pelo D-Bus da sessão.
class ShellKeyboard : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool isOpen READ isOpen NOTIFY isOpenChanged)
public:
    using QObject::QObject;
    bool isOpen() const { return m_isOpen; }
    // false se o shell não estiver rodando (navegador aberto fora do Lobby).
    Q_INVOKABLE bool request(const QString &question, const QString &caption, bool password);
signals:
    void answered(const QString &caption);
    void cancelled();
    void isOpenChanged();
private:
    bool m_isOpen = false;
};
