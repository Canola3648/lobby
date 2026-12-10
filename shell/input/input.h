// Input: joins keyboard, mouse and controllers into a single stream of actions.
//
// Every screen reacts to actions (Confirm, Back, directions...), never to
// specific keys or buttons. This object also decides which device shows in the
// footer and which glyphs the hints show.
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
    // Glyphs of the footer hints, by the mockup keys: A, B, X, Y, +, L, R, LS.
    Q_PROPERTY(QVariantMap glyphs READ glyphs NOTIFY glyphsChanged)
    // The cursor hides after a few seconds without moving and comes back when
    // the mouse moves.
    Q_PROPERTY(bool showCursor READ showCursor NOTIFY showCursorChanged)
    // With a game in front, keyboard, mouse and buttons go to the game; the
    // shell only listens to Home (press or hold).
    Q_PROPERTY(bool gameMode READ gameMode WRITE setGameMode NOTIFY gameModeChanged)
    // A password card (polkit or online service) is open: the screens below do
    // not react to buttons. Main turns it on.
    Q_PROPERTY(bool cardOpen MEMBER m_cardOpen NOTIFY cardOpenChanged)
    // Connected controllers, in player order: [{ id, family ("xbox", "playstation"...),
    // name, player (1, 2...; 0 = no number) }].
    Q_PROPERTY(QVariantList controllers READ controllers NOTIFY controllersChanged)
    // "Change order": each controller presses L + R to take the next number.
    Q_PROPERTY(bool settingOrder READ settingOrder NOTIFY controllersChanged)

public:
    enum Action {
        None,
        Up, Down, Left, Right,
        Confirm, Back,
        ActionX,   // top button (X in the Nintendo convention)
        ActionY,   // left button (Y in the Nintendo convention)
        Plus, Minus, L, R, Home,
        LeftStick, // pressing the left stick (LS)
        HomeHeld, // holding Home: quick menu
        Capture,      // capture button, View + LB or Print Screen (press and release)
        CaptureHeld // holding capture: saves the last 30 s as video
    };
    Q_ENUM(Action)

    enum Device { Keyboard, Generic, Xbox, PlayStation, Nintendo, Handheld };
    Q_ENUM(Device)

    // Controller buttons by physical POSITION, not by label.
    enum Button {
        FaceDown, FaceRight, FaceLeft, FaceUp,
        DpadUp, DpadDown, DpadLeft, DpadRight,
        LButton, RButton, PlusButton, MinusButton, HomeButton, LsButton,
        CaptureButton // Share (Xbox Series), Create (PS5), Capture (Nintendo): SDL's MISC1
    };
    Q_ENUM(Button)

    // Where confirm is. Auto: Nintendo on the right, the others at the bottom.
    enum Layout { LayoutAuto, ConfirmBottom, ConfirmRight };
    Q_ENUM(Layout)

    // No default constructor: this way QML uses create() and shares the C++ instance.
    explicit Input(QObject *parent);

    static Input *instance();
    static Input *create(QQmlEngine *, QJSEngine *);

    // Pure rules (testable without hardware).
    static Action buttonAction(Device family, Button btn, Layout layout);
    static QString glyph(Device device, Action action, Layout layout);

    Device device() const { return m_device; }
    QString deviceName() const;
    bool controllerConnected() const { return !m_controllers.isEmpty(); }
    int controllerCount() const { return int(m_controllers.size()); }
    Layout forcedLayout() const { return m_layout; }
    void setForcedLayout(Layout layout);
    QVariantMap glyphs() const;

    // Called by the controllers backend (SDL), and by the tests/simulation.
    Q_INVOKABLE void connectController(int id, Input::Device family, const QString &name = QString());
    Q_INVOKABLE void disconnectController(int id);
    Q_INVOKABLE void controllerButton(int id, Input::Button btn, bool down);

    // Triggers an action as if it came from a device.
    Q_INVOKABLE void trigger(Input::Action action);

    static Action keyAction(int key);
    static QString familyName(Device family);

    QVariantList controllers() const;
    bool settingOrder() const { return m_settingOrder; }
    // Player number (1, 2...) or 0.
    int player(int id) const;
    Q_INVOKABLE void startOrder();
    Q_INVOKABLE void finishOrder();
    // Makes the controller vibrate (id -1 = all), to tell which is which.
    Q_INVOKABLE void rumble(int id = -1, int ms = 600);

    // Counts real mouse movements. Hovering only selects when the mouse really
    // moved (and not when the screen scrolled under a still cursor).
    quint64 mouseMovements() const { return m_mouseMovements; }

    bool showCursor() const { return m_showCursor; }
    bool gameMode() const { return m_gameMode; }
    void setGameMode(bool mode);
    // Home acts on release; held for this long it becomes HomeHeld.
    static constexpr int homeHoldTimeMs = 500;
    // Idle time until the cursor hides (default 5 s).
    void setCursorHideTime(int ms) { m_hideCursor.setInterval(ms); }

signals:
    void cardOpenChanged();
    void actionFired(Input::Action action);
    // Any use (button, key, mouse). Used for the inactivity lock.
    void activity();
    void deviceChanged();
    void controllersChanged();
    void forcedLayoutChanged();
    void glyphsChanged();
    void showCursorChanged();
    void gameModeChanged();
    // For the controllers backend (SDL).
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

    // Repeat while holding the controller D-pad/stick.
    QTimer m_repeat;
    Action m_heldDirection = None;
    int m_controllerHolding = -1;
    quint64 m_mouseMovements = 0;
    void setShowCursor(bool isVisible);
    QTimer m_hideCursor;
    bool m_showCursor = true;
    // Blank system cursor: idle for 5 s or in the game (there the compositor
    // draws the cursor the game itself asks for).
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
    // Capture: press and release = picture; hold = CaptureHeld (video).
    void capturePressed();
    void captureReleased();
    QTimer m_captureHold;
    bool m_capturePressed = false;
    bool m_captureUsed = false;
    int m_captureByCombo = -1; // controller that did View + LB (releasing LB releases the capture)
    // Controllers with View/Select held (View + LB = capture, for those without the
    // button).
    QSet<int> m_minusHeld;
    // Ordem dos jogadores (ids), nomes dos controles e o "Mudar ordem".
    QList<int> m_order;
    QHash<int, QString> m_names;
    bool m_settingOrder = false;
    QList<int> m_newOrder;
    QHash<int, int> m_lr; // bits: 1 = L, 2 = R
};
