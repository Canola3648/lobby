#include "input.h"
#include "i18n.h"

#include <QCursor>
#include <QGuiApplication>
#include <QInputMethodQueryEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlEngine>
#include <QWindow>

namespace {
constexpr int repeatDelayMs = 400;
constexpr int repeatIntervalMs = 110;

Input::Layout effectiveLayout(Input::Device family, Input::Layout forced)
{
    if (forced != Input::LayoutAuto)
        return forced;
    return family == Input::Nintendo ? Input::ConfirmRight : Input::ConfirmBottom;
}

// Rótulo de cada posição física, por família de controle.
QString label(Input::Device d, Input::Button b)
{
    using E = Input;
    switch (d) {
    case E::PlayStation:
        switch (b) {
        case E::FaceDown: return QStringLiteral("✕");
        case E::FaceRight: return QStringLiteral("○");
        case E::FaceLeft: return QStringLiteral("□");
        case E::FaceUp: return QStringLiteral("△");
        case E::PlusButton: return QStringLiteral("OPT");
        case E::LButton: return QStringLiteral("L1");
        case E::RButton: return QStringLiteral("R1");
        case E::LsButton: return QStringLiteral("L3");
        default: break;
        }
        break;
    case E::Nintendo:
        switch (b) {
        case E::FaceDown: return QStringLiteral("B");
        case E::FaceRight: return QStringLiteral("A");
        case E::FaceLeft: return QStringLiteral("Y");
        case E::FaceUp: return QStringLiteral("X");
        case E::PlusButton: return QStringLiteral("+");
        case E::LButton: return QStringLiteral("L");
        case E::RButton: return QStringLiteral("R");
        case E::LsButton: return QStringLiteral("LS");
        default: break;
        }
        break;
    default: // Xbox, genérico e portátil seguem o padrão Xbox.
        switch (b) {
        case E::FaceDown: return QStringLiteral("A");
        case E::FaceRight: return QStringLiteral("B");
        case E::FaceLeft: return QStringLiteral("X");
        case E::FaceUp: return QStringLiteral("Y");
        case E::PlusButton: return QStringLiteral("≡");
        case E::LButton: return d == E::Xbox ? QStringLiteral("LB") : QStringLiteral("L");
        case E::RButton: return d == E::Xbox ? QStringLiteral("RB") : QStringLiteral("R");
        case E::LsButton: return QStringLiteral("LS");
        default: break;
        }
    }
    return {};
}
} // namespace

Input::Input(QObject *parent)
    : QObject(parent)
{
    m_repeat.setSingleShot(false);
    connect(&m_repeat, &QTimer::timeout, this, &Input::repeatDirection);

    m_captureHold.setSingleShot(true);
    m_captureHold.setInterval(homeHoldTimeMs);
    connect(&m_captureHold, &QTimer::timeout, this, [this] {
        m_captureUsed = true;
        trigger(CaptureHeld);
    });
    m_homeHold.setSingleShot(true);
    m_homeHold.setInterval(homeHoldTimeMs);
    connect(&m_homeHold, &QTimer::timeout, this, [this] {
        if (m_homePressed) {
            m_homeUsed = true;
            trigger(HomeHeld);
        }
    });

    m_hideCursor.setSingleShot(true);
    m_hideCursor.setInterval(5000);
    connect(&m_hideCursor, &QTimer::timeout, this, [this] { setShowCursor(false); });
}

void Input::setShowCursor(bool isVisible)
{
    if (isVisible != m_showCursor) {
        m_showCursor = isVisible;
        emit showCursorChanged();
    }
    applyCursor();
}

void Input::applyCursor()
{
    const bool blank = m_gameMode || !m_showCursor;
    if (blank == m_cursorBlank)
        return;
    m_cursorBlank = blank;
    // O cursor em branco vale para todas as janelas do shell (no eglfs, esconde o do KMS).
    if (blank)
        QGuiApplication::setOverrideCursor(QCursor(Qt::BlankCursor));
    else
        QGuiApplication::restoreOverrideCursor();
}

Input *Input::instance()
{
    static Input *single = [] {
        auto *e = new Input(qApp);
        qApp->installEventFilter(e);
        e->m_hideCursor.start();
        return e;
    }();
    return single;
}

Input *Input::create(QQmlEngine *, QJSEngine *)
{
    auto *e = instance();
    QJSEngine::setObjectOwnership(e, QJSEngine::CppOwnership);
    return e;
}

Input::Action Input::buttonAction(Device family, Button btn, Layout layout)
{
    const bool onRight = effectiveLayout(family, layout) == ConfirmRight;
    switch (btn) {
    case FaceDown: return onRight ? Back : Confirm;
    case FaceRight: return onRight ? Confirm : Back;
    case FaceUp: return ActionX;
    case FaceLeft: return ActionY;
    case DpadUp: return Up;
    case DpadDown: return Down;
    case DpadLeft: return Left;
    case DpadRight: return Right;
    case LButton: return L;
    case RButton: return R;
    case PlusButton: return Plus;
    case MinusButton: return Minus;
    case HomeButton: return Home;
    case LsButton: return LeftStick;
    case CaptureButton: return Capture;
    }
    return None;
}

QString Input::glyph(Device device, Action action, Layout layout)
{
    if (device == Keyboard) {
        switch (action) {
        case Confirm: return QStringLiteral("Enter");
        case Back: return QStringLiteral("Esc");
        case ActionX: return QStringLiteral("F1");
        case ActionY: return QStringLiteral("F2");
        case Plus: return QStringLiteral("F3");
        case L: return QStringLiteral("PgUp");
        case R: return QStringLiteral("PgDn");
        case LeftStick: return QStringLiteral("Shift");
        default: return {};
        }
    }
    // O glifo é o rótulo do botão físico que dispara a ação nesse controle.
    for (int b = FaceDown; b <= LsButton; ++b) {
        if (buttonAction(device, Button(b), layout) == action)
            return label(device, Button(b));
    }
    return {};
}

QString Input::deviceName() const
{
    return familyName(m_device);
}

QString Input::familyName(Device family)
{
    switch (family) {
    case Keyboard: return QStringLiteral("keyboard");
    case Generic: return QStringLiteral("generic");
    case Xbox: return QStringLiteral("xbox");
    case PlayStation: return QStringLiteral("playstation");
    case Nintendo: return QStringLiteral("nintendo");
    case Handheld: return QStringLiteral("handheld");
    }
    return {};
}

void Input::setForcedLayout(Layout layout)
{
    if (layout == m_layout)
        return;
    m_layout = layout;
    emit forcedLayoutChanged();
    emit glyphsChanged();
}

QVariantMap Input::glyphs() const
{
    return {
        {QStringLiteral("A"), glyph(m_device, Confirm, m_layout)},
        {QStringLiteral("B"), glyph(m_device, Back, m_layout)},
        {QStringLiteral("X"), glyph(m_device, ActionX, m_layout)},
        {QStringLiteral("Y"), glyph(m_device, ActionY, m_layout)},
        {QStringLiteral("+"), glyph(m_device, Plus, m_layout)},
        {QStringLiteral("L"), glyph(m_device, L, m_layout)},
        {QStringLiteral("R"), glyph(m_device, R, m_layout)},
        {QStringLiteral("LS"), glyph(m_device, LeftStick, m_layout)},
    };
}

void Input::connectController(int id, Device family, const QString &name)
{
    if (family == Keyboard)
        family = Generic;
    m_controllers.insert(id, family);
    m_names.insert(id, name);
    if (!m_order.contains(id))
        m_order.append(id);
    emit orderChanged();
    // Com vários controles, o rodapé mostra o que deu o último comando.
    // Conectar também conta como comando: quem acabou de pegar o controle quer usá-lo.
    m_lastController = id;
    emit controllersChanged();
    updateDevice();
}

void Input::disconnectController(int id)
{
    m_minusHeld.remove(id);
    m_lr.remove(id);
    m_names.remove(id);
    m_newOrder.removeAll(id);
    if (m_order.removeAll(id) > 0)
        emit orderChanged();
    if (!m_controllers.remove(id))
        return;
    if (m_controllerHolding == id) {
        m_repeat.stop();
        m_heldDirection = None;
        m_controllerHolding = -1;
    }
    if (m_lastController == id)
        m_lastController = m_controllers.isEmpty() ? -1 : m_controllers.keyBegin().operator*();
    emit controllersChanged();
    updateDevice();
}

void Input::homePressed()
{
    if (m_homePressed)
        return;
    m_homePressed = true;
    m_homeUsed = false;
    m_homeHold.start();
}

void Input::homeReleased()
{
    if (!m_homePressed)
        return;
    m_homePressed = false;
    m_homeHold.stop();
    if (!m_homeUsed)
        trigger(Home);
}

void Input::capturePressed()
{
    if (m_capturePressed)
        return;
    m_capturePressed = true;
    m_captureUsed = false;
    m_captureHold.start();
}

void Input::captureReleased()
{
    if (!m_capturePressed)
        return;
    m_capturePressed = false;
    m_captureByCombo = -1;
    m_captureHold.stop();
    if (!m_captureUsed)
        trigger(Capture);
}

void Input::setGameMode(bool mode)
{
    if (mode == m_gameMode)
        return;
    m_gameMode = mode;
    m_repeat.stop();
    m_heldDirection = None;
    // No jogo, o cursor é o que o jogo pede (desenhado pelo compositor dos
    // jogos) e também some depois de 5 s parado.
    m_hideCursor.start();
    applyCursor();
    emit gameModeChanged();
}

void Input::controllerButton(int id, Button btn, bool down)
{
    if (!m_controllers.contains(id))
        return;
    if (btn == HomeButton) {
        if (m_lastController != id && down) {
            m_lastController = id;
            updateDevice();
        }
        down ? homePressed() : homeReleased();
        return;
    }
    // Captura: vale em qualquer tela, também por cima do jogo.
    if (btn == CaptureButton) {
        down ? capturePressed() : captureReleased();
        return;
    }
    if (btn == MinusButton) {
        if (down)
            m_minusHeld.insert(id);
        else
            m_minusHeld.remove(id);
    }
    // Mudar ordem: L + R juntos dão o próximo número de jogador.
    if (btn == LButton || btn == RButton) {
        const int bit = btn == LButton ? 1 : 2;
        int &lr = m_lr[id];
        lr = down ? (lr | bit) : (lr & ~bit);
        if (m_settingOrder && lr == 3 && !m_newOrder.contains(id)) {
            m_newOrder.append(id);
            emit controllersChanged();
            emit requestedVibration(id, 250);
            return;
        }
    }
    if (btn == LButton && down && m_minusHeld.contains(id)) {
        m_captureByCombo = id;
        capturePressed();
        return;
    }
    if (btn == LButton && !down && m_captureByCombo == id) {
        captureReleased();
        return;
    }
    // No jogo, os botões são só do jogo.
    if (m_gameMode)
        return;
    const Action action = buttonAction(m_controllers.value(id), btn, m_layout);
    const bool direction = action == Up || action == Down || action == Left || action == Right;

    if (!down) {
        if (direction && action == m_heldDirection && id == m_controllerHolding) {
            m_repeat.stop();
            m_heldDirection = None;
        }
        return;
    }

    if (m_lastController != id) {
        m_lastController = id;
        updateDevice();
    }
    if (direction) {
        m_heldDirection = action;
        m_controllerHolding = id;
        m_repeat.start(repeatDelayMs);
    }
    trigger(action);
}

QVariantList Input::controllers() const
{
    QVariantList list;
    // Na ordem dos jogadores; no "Mudar ordem", quem já apertou L + R primeiro.
    QList<int> ids = m_settingOrder ? m_newOrder : m_order;
    for (int id : m_order)
        if (!ids.contains(id))
            ids.append(id);
    for (int id : std::as_const(ids)) {
        const QString name = m_names.value(id);
        list << QVariantMap{
            { QStringLiteral("id"), id },
            { QStringLiteral("family"), familyName(m_controllers.value(id)) },
            { QStringLiteral("name"), name.isEmpty() ? trUi("Controller") : name },
            { QStringLiteral("player"), player(id) },
        };
    }
    return list;
}

int Input::player(int id) const
{
    return int((m_settingOrder ? m_newOrder : m_order).indexOf(id)) + 1;
}

void Input::startOrder()
{
    m_settingOrder = true;
    m_newOrder.clear();
    emit controllersChanged();
}

void Input::finishOrder()
{
    if (!m_settingOrder)
        return;
    // Quem não apertou L + R vai para o fim, na ordem de antes.
    for (int id : std::as_const(m_order))
        if (!m_newOrder.contains(id))
            m_newOrder.append(id);
    m_order = m_newOrder;
    m_newOrder.clear();
    m_settingOrder = false;
    emit controllersChanged();
    emit orderChanged();
}

void Input::rumble(int id, int ms)
{
    if (id >= 0) {
        emit requestedVibration(id, ms);
        return;
    }
    for (int c : std::as_const(m_order))
        emit requestedVibration(c, ms);
}

void Input::trigger(Action action)
{
    if (action != None) {
        emit activity();
        emit actionFired(action);
    }
}

void Input::repeatDirection()
{
    if (m_heldDirection == None) {
        m_repeat.stop();
        return;
    }
    m_repeat.setInterval(repeatIntervalMs);
    trigger(m_heldDirection);
}

void Input::updateDevice()
{
    // O controle tem prioridade: teclado e mouse só aparecem sem nenhum controle.
    const Device newOne = m_controllers.isEmpty() ? Keyboard : m_controllers.value(m_lastController, Generic);
    if (newOne == m_device)
        return;
    m_device = newOne;
    emit deviceChanged();
    emit glyphsChanged();
}

Input::Action Input::keyAction(int key)
{
    switch (key) {
    case Qt::Key_Up: return Up;
    case Qt::Key_Down: return Down;
    case Qt::Key_Left: return Left;
    case Qt::Key_Right: return Right;
    case Qt::Key_Return:
    case Qt::Key_Enter: return Confirm;
    case Qt::Key_Escape: return Back;
    case Qt::Key_F1: return ActionX;
    case Qt::Key_F2: return ActionY;
    case Qt::Key_F3: return Plus;
    case Qt::Key_PageUp: return L;
    case Qt::Key_PageDown: return R;
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_Meta: return Home;
    case Qt::Key_Print: return Capture;
    default: return None;
    }
}

bool Input::eventFilter(QObject *obj, QEvent *event)
{
    // Só no nível da janela, para cada evento ser tratado uma vez.
    if (!obj->isWindowType())
        return false;

    // Super é o Home do teclado (apertar ou segurar), também durante o jogo.
    if (event->type() == QEvent::KeyPress || event->type() == QEvent::KeyRelease) {
        const auto *key = static_cast<QKeyEvent *>(event);
        if (keyAction(key->key()) == Home) {
            if (!key->isAutoRepeat())
                event->type() == QEvent::KeyPress ? homePressed() : homeReleased();
            return true;
        }
        // Print Screen captura em qualquer tela, também no jogo.
        if (key->key() == Qt::Key_Print) {
            if (!key->isAutoRepeat())
                event->type() == QEvent::KeyPress ? capturePressed() : captureReleased();
            return true;
        }
    }
    if (m_gameMode) {
        if (event->type() == QEvent::KeyPress)
            emit activity();
        if (event->type() == QEvent::MouseMove) {
            const QPointF pos = static_cast<QMouseEvent *>(event)->globalPosition();
            if (pos != m_mousePos) {
                m_mousePos = pos;
                setShowCursor(true);
                m_hideCursor.start();
                emit activity();
            }
        }
        return false;
    }

    if (event->type() == QEvent::KeyPress) {
        // Campo de texto com foco recebe as teclas normalmente.
        if (QObject *focused = QGuiApplication::focusObject()) {
            QInputMethodQueryEvent query(Qt::ImEnabled);
            QCoreApplication::sendEvent(focused, &query);
            if (query.value(Qt::ImEnabled).toBool())
                return false;
        }
        const auto *key = static_cast<QKeyEvent *>(event);
        const Action action = keyAction(key->key());
        if (action == None) {
            emit activity();
            return false;
        }
        trigger(action);
        return true;
    }

    // Toque na tela: vira clique (o Qt sintetiza o mouse), mas sem cursor.
    if (event->type() == QEvent::TouchBegin || event->type() == QEvent::TouchUpdate) {
        setShowCursor(false);
        emit activity();
        return false;
    }

    if (event->type() == QEvent::MouseMove) {
        const auto *mouse = static_cast<QMouseEvent *>(event);
        const QPointF pos = mouse->globalPosition();
        const bool fromTouch = mouse->source() != Qt::MouseEventNotSynthesized
            || (mouse->device() && mouse->device()->type() == QInputDevice::DeviceType::TouchScreen);
        if (pos != m_mousePos) {
            m_mousePos = pos;
            ++m_mouseMovements;
            if (fromTouch) {
                emit activity();
                return false;
            }
            setShowCursor(true);
            m_hideCursor.start();
            emit activity();
        }
        return false;
    }

    if (event->type() == QEvent::MouseButtonPress) {
        // Botão direito do mouse = voltar, em qualquer lugar.
        if (static_cast<QMouseEvent *>(event)->button() == Qt::RightButton) {
            trigger(Back);
            return true;
        }
    }
    return false;
}
