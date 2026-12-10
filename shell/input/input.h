// Entrada: junta teclado, mouse e controles num só fluxo de ações.
//
// Toda tela reage a ações (Confirmar, Voltar, direções...), nunca a teclas ou
// botões específicos. Este objeto também decide qual dispositivo aparece no
// rodapé e quais glifos as dicas mostram.
#pragma once

#include <QHash>
#include <QSet>
#include <QObject>
#include <QPointF>
#include <QTimer>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Input : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(Device device READ device NOTIFY deviceChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceChanged)
    Q_PROPERTY(bool controllerConnected READ controllerConnected NOTIFY controllersChanged)
    Q_PROPERTY(int controllerCount READ controllerCount NOTIFY controllersChanged)
    Q_PROPERTY(Layout forcedLayout READ forcedLayout WRITE setForcedLayout NOTIFY forcedLayoutChanged)
    // Glifos das dicas do rodapé, pelas chaves do mockup: A, B, X, Y, +, L, R, LS.
    Q_PROPERTY(QVariantMap glyphs READ glyphs NOTIFY glyphsChanged)
    // O cursor some depois de alguns segundos parado e volta ao mexer o mouse.
    Q_PROPERTY(bool showCursor READ showCursor NOTIFY showCursorChanged)
    // Com um jogo na frente, teclado, mouse e botões vão para o jogo; o shell
    // só escuta o Home (apertar ou segurar).
    Q_PROPERTY(bool gameMode READ gameMode WRITE setGameMode NOTIFY gameModeChanged)
    // Um cartão de senha (polkit ou Serviço online) está aberto: as telas por
    // baixo não reagem aos botões. Quem liga é o Main.
    Q_PROPERTY(bool cardOpen MEMBER m_cardOpen NOTIFY cardOpenChanged)
    // Controles conectados, na ordem dos jogadores:
    // [{ id, familia ("xbox", "playstation"...), nome, jogador (1, 2...; 0 = sem número) }].
    Q_PROPERTY(QVariantList controllers READ controllers NOTIFY controllersChanged)
    // "Mudar ordem": cada controle aperta L + R para pegar o próximo número.
    Q_PROPERTY(bool settingOrder READ settingOrder NOTIFY controllersChanged)

public:
    enum Action {
        None,
        Up, Down, Left, Right,
        Confirm, Back,
        ActionX,   // botão de cima (X no padrão Nintendo)
        ActionY,   // botão da esquerda (Y no padrão Nintendo)
        Plus, Minus, L, R, Home,
        LeftStick, // apertar o analógico esquerdo (LS)
        HomeHeld, // segurar o Home: menu rápido
        Capture,      // botão de captura, View + LB ou Print Screen (apertar e soltar)
        CaptureHeld // segurar a captura: salva os últimos 30 s em vídeo
    };
    Q_ENUM(Action)

    enum Device { Keyboard, Generic, Xbox, PlayStation, Nintendo, Handheld };
    Q_ENUM(Device)

    // Botões do controle pela POSIÇÃO física, não pelo rótulo.
    enum Button {
        FaceDown, FaceRight, FaceLeft, FaceUp,
        DpadUp, DpadDown, DpadLeft, DpadRight,
        LButton, RButton, PlusButton, MinusButton, HomeButton, LsButton,
        CaptureButton // Share (Xbox Series), Create (PS5), Capture (Nintendo): MISC1 do SDL
    };
    Q_ENUM(Button)

    // Onde fica o confirmar. Auto: Nintendo à direita, os demais embaixo.
    enum Layout { LayoutAuto, ConfirmBottom, ConfirmRight };
    Q_ENUM(Layout)

    // Sem construtor padrão: assim o QML usa create() e compartilha a instância do C++.
    explicit Input(QObject *parent);

    static Input *instance();
    static Input *create(QQmlEngine *, QJSEngine *);

    // Regras puras (testáveis sem hardware).
    static Action buttonAction(Device family, Button btn, Layout layout);
    static QString glyph(Device device, Action action, Layout layout);

    Device device() const { return m_device; }
    QString deviceName() const;
    bool controllerConnected() const { return !m_controllers.isEmpty(); }
    int controllerCount() const { return int(m_controllers.size()); }
    Layout forcedLayout() const { return m_layout; }
    void setForcedLayout(Layout layout);
    QVariantMap glyphs() const;

    // Chamados pelo backend de controles (SDL) — e pelos testes/simulação.
    Q_INVOKABLE void connectController(int id, Input::Device family, const QString &name = QString());
    Q_INVOKABLE void disconnectController(int id);
    Q_INVOKABLE void controllerButton(int id, Input::Button btn, bool down);

    // Dispara uma ação como se viesse de um dispositivo.
    Q_INVOKABLE void trigger(Input::Action action);

    static Action keyAction(int key);
    static QString familyName(Device family);

    QVariantList controllers() const;
    bool settingOrder() const { return m_settingOrder; }
    // Número do jogador (1, 2...) ou 0.
    int player(int id) const;
    Q_INVOKABLE void startOrder();
    Q_INVOKABLE void finishOrder();
    // Faz o controle vibrar (id -1 = todos), para achar qual é qual.
    Q_INVOKABLE void rumble(int id = -1, int ms = 600);

    // Conta movimentos reais do mouse. O "passar por cima" só seleciona
    // quando o mouse mexeu de verdade (e não quando a tela rolou por baixo
    // de um cursor parado).
    quint64 mouseMovements() const { return m_mouseMovements; }

    bool showCursor() const { return m_showCursor; }
    bool gameMode() const { return m_gameMode; }
    void setGameMode(bool mode);
    // O Home age ao soltar; segurando por este tempo vira HomeSegurado.
    static constexpr int homeHoldTimeMs = 500;
    // Tempo parado até esconder o cursor (padrão 5 s).
    void setCursorHideTime(int ms) { m_hideCursor.setInterval(ms); }

signals:
    void cardOpenChanged();
    void actionFired(Input::Action action);
    // Qualquer uso (botão, tecla, mouse). Serve para o bloqueio por inatividade.
    void activity();
    void deviceChanged();
    void controllersChanged();
    void forcedLayoutChanged();
    void glyphsChanged();
    void showCursorChanged();
    void gameModeChanged();
    // Para o backend de controles (SDL).
    void requestedVibration(int id, int ms);
    void orderChanged();

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private:
    void updateDevice();
    void repeatDirection();

    QHash<int, Device> m_controllers;
    int m_lastController = -1;
    Device m_device = Keyboard;
    Layout m_layout = LayoutAuto;

    // Repetição ao segurar direcional/analógico do controle.
    QTimer m_repeat;
    Action m_heldDirection = None;
    int m_controllerHolding = -1;
    quint64 m_mouseMovements = 0;
    void setShowCursor(bool isVisible);
    QTimer m_hideCursor;
    bool m_showCursor = true;
    // Cursor do sistema em branco: parado há 5 s ou no jogo (lá o compositor
    // desenha o cursor que o próprio jogo pede).
    bool m_cursorBlank = false;
    void applyCursor();
    QPointF m_mousePos;
    bool m_gameMode = false;
    bool m_cardOpen = false;

    // Home: apertar e soltar = Home; segurar = HomeSegurado.
    void homePressed();
    void homeReleased();
    QTimer m_homeHold;
    bool m_homePressed = false;
    bool m_homeUsed = false;
    // Captura: apertar e soltar = foto; segurar = CapturaSegurada (vídeo).
    void capturePressed();
    void captureReleased();
    QTimer m_captureHold;
    bool m_capturePressed = false;
    bool m_captureUsed = false;
    int m_captureByCombo = -1; // controle que fez View + LB (soltar o LB solta a captura)
    // Controles com View/Select segurado (View + LB = captura, para quem não tem o botão).
    QSet<int> m_minusHeld;
    // Ordem dos jogadores (ids), nomes dos controles e o "Mudar ordem".
    QList<int> m_order;
    QHash<int, QString> m_names;
    bool m_settingOrder = false;
    QList<int> m_newOrder;
    QHash<int, int> m_lr; // bits: 1 = L, 2 = R
};
