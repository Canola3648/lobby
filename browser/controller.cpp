#include "controller.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QDateTime>
#include <QQuickWindow>
#include <QSettings>
#include <QWheelEvent>
#include <QtMath>

#include <SDL.h>

namespace {
constexpr int intervalMs = 8;
constexpr qreal deadZone = 0.18;
constexpr qreal maxSpeed = 1400.0; // px/s with the stick at the edge
constexpr qreal dpadSpeed = 600.0;
constexpr qreal maxScroll = 2400.0;    // px/s

qreal axis(Sint16 v)
{
    const qreal x = qBound(-1.0, v / 32767.0, 1.0);
    if (qAbs(x) < deadZone)
        return 0;
    // Curve: precise near the center, fast at the edge.
    const qreal t = (qAbs(x) - deadZone) / (1.0 - deadZone);
    return std::copysign(t * t, x);
}
} // namespace

Controller::Controller(QObject *parent)
    : QObject(parent)
{
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    // Layout forced in Controllers and sensors (same setting as the shell).
    m_forcedLayout = QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch"))
                          .value(QStringLiteral("controllers/layout"), 0).toInt();
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        qWarning("lblaunch-browser: SDL did not start, no controller: %s", SDL_GetError());
        return;
    }
    connect(&m_reading, &QTimer::timeout, this, &Controller::read);
    m_reading.start(intervalMs);
}

Controller::~Controller()
{
    for (auto *c : std::as_const(m_controllers))
        SDL_GameControllerClose(c);
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}

void Controller::setWindow(QQuickWindow *win)
{
    m_win = win;
    m_cursor = QPointF(win->width() / 2.0, win->height() / 2.0);
    win->installEventFilter(this);
    emit cursorChanged();
}

QVariantMap Controller::labels() const
{
    // Label of each position (bottom, right, left, top) by family, as in the
    // shell footer; confirm/back follow the layout.
    const Family f = m_families.value(m_last, m_families.isEmpty() ? Generic : m_families.cbegin().value());
    QString down = QStringLiteral("A"), rightArea = QStringLiteral("B"), leftArea = QStringLiteral("X"), up = QStringLiteral("Y");
    QString plus = QStringLiteral("≡"), l = QStringLiteral("L"), r = QStringLiteral("R");
    if (f == PlayStation) {
        down = QStringLiteral("✕"); rightArea = QStringLiteral("○"); leftArea = QStringLiteral("□"); up = QStringLiteral("△");
        plus = QStringLiteral("OPT"); l = QStringLiteral("L1"); r = QStringLiteral("R1");
    } else if (f == Nintendo) {
        down = QStringLiteral("B"); rightArea = QStringLiteral("A"); leftArea = QStringLiteral("Y"); up = QStringLiteral("X");
        plus = QStringLiteral("+");
    } else if (f == Xbox) {
        l = QStringLiteral("LB"); r = QStringLiteral("RB");
    }
    const bool onRight = confirmRight(m_last);
    return { { QStringLiteral("confirm"), onRight ? rightArea : down }, { QStringLiteral("back"), onRight ? down : rightArea },
             { QStringLiteral("up"), up }, { QStringLiteral("left"), leftArea }, { QStringLiteral("plus"), plus },
             { QStringLiteral("l"), l }, { QStringLiteral("r"), r } };
}

bool Controller::confirmRight(int instance) const
{
    if (m_forcedLayout == 1)
        return false;
    if (m_forcedLayout == 2)
        return true;
    return m_families.value(instance, Generic) == Nintendo;
}

void Controller::resetAxes()
{
    m_ex = m_ey = m_rx = m_ry = 0;
    m_dx = m_dy = 0;
    m_menuDirection = 0;
}

void Controller::key(int code)
{
    if (!m_win)
        return;
    QKeyEvent press(QEvent::KeyPress, code, Qt::NoModifier);
    QGuiApplication::sendEvent(m_win, &press);
    QKeyEvent release(QEvent::KeyRelease, code, Qt::NoModifier);
    QGuiApplication::sendEvent(m_win, &release);
}

void Controller::setListMode(bool l)
{
    if (m_list == l)
        return;
    m_list = l;
    resetAxes();
    emit listModeChanged();
}

void Controller::setMenuMode(bool m)
{
    if (m_menu == m)
        return;
    m_menu = m;
    resetAxes();
    emit menuModeChanged();
}

void Controller::setIsPaused(bool p)
{
    if (m_isPaused == p)
        return;
    m_isPaused = p;
    resetAxes();
    emit isPausedChanged();
}

bool Controller::eventFilter(QObject *obj, QEvent *event)
{
    // Real mouse click: the list is handled by the mouse.
    if (!m_synthetic && event->type() == QEvent::MouseButtonPress)
        setListMode(false);
    // Real mouse: hides the controller cursor and follows the mouse.
    if (!m_synthetic && event->type() == QEvent::MouseMove) {
        m_cursor = static_cast<QMouseEvent *>(event)->position();
        if (m_showCursor) {
            m_showCursor = false;
            emit cursorChanged();
        }
    }
    return QObject::eventFilter(obj, event);
}

void Controller::read()
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:
            if (auto *c = SDL_GameControllerOpen(e.cdevice.which)) {
                const int id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
                m_controllers.insert(id, c);
                Family f = Generic;
                switch (SDL_GameControllerGetType(c)) {
                case SDL_CONTROLLER_TYPE_XBOX360:
                case SDL_CONTROLLER_TYPE_XBOXONE: f = Xbox; break;
                case SDL_CONTROLLER_TYPE_PS3:
                case SDL_CONTROLLER_TYPE_PS4:
                case SDL_CONTROLLER_TYPE_PS5: f = PlayStation; break;
                case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
                case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
                case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
                case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: f = Nintendo; break;
                default: break;
                }
                m_families.insert(id, f);
                if (m_last < 0)
                    m_last = id;
                // With a controller, the cursor shows right away (the real mouse
                // hides it).
                m_showCursor = true;
                emit cursorChanged();
                emit connectedChanged();
            }
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (auto *c = m_controllers.take(e.cdevice.which)) {
                SDL_GameControllerClose(c);
                m_families.remove(e.cdevice.which);
                if (m_last == e.cdevice.which)
                    m_last = m_controllers.isEmpty() ? -1 : m_controllers.cbegin().key();
                if (m_controllers.isEmpty() && m_showCursor) {
                    m_showCursor = false;
                    emit cursorChanged();
                }
                emit connectedChanged();
            }
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            if (m_isPaused)
                break;
            const bool isDown = e.type == SDL_CONTROLLERBUTTONDOWN;
            const auto b = SDL_GameControllerButton(e.cbutton.button);
            // Each controller follows its own convention; the labels follow the last
            // one used.
            if (isDown && e.cbutton.which != m_last) {
                m_last = e.cbutton.which;
                emit connectedChanged();
            }
            // Direcional: move o cursor enquanto segurado.
            if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
                m_dx = isDown ? (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? -1 : 1) : 0;
            if (b == SDL_CONTROLLER_BUTTON_DPAD_UP || b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)
                m_dy = isDown ? (b == SDL_CONTROLLER_BUTTON_DPAD_UP ? -1 : 1) : 0;
            if (!isDown)
                break;
            // SDL's A/B are positions (bottom/right). Nintendo confirms on the
            // right.
            const bool down = b == SDL_CONTROLLER_BUTTON_A, rightArea = b == SDL_CONTROLLER_BUTTON_B;
            const bool onRight = confirmRight(e.cbutton.which);
            if ((down && !onRight) || (rightArea && onRight))
                press(QStringLiteral("confirm"));
            else if (down || rightArea)
                press(QStringLiteral("back"));
            else if (b == SDL_CONTROLLER_BUTTON_Y)
                press(QStringLiteral("up"));
            else if (b == SDL_CONTROLLER_BUTTON_X)
                press(QStringLiteral("left"));
            else if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
                press(QStringLiteral("l"));
            else if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
                press(QStringLiteral("r"));
            else if (b == SDL_CONTROLLER_BUTTON_START)
                press(QStringLiteral("plus"));
            break;
        }
        case SDL_CONTROLLERAXISMOTION:
            if (m_isPaused)
                break;
            switch (e.caxis.axis) {
            case SDL_CONTROLLER_AXIS_LEFTX: m_ex = axis(e.caxis.value); break;
            case SDL_CONTROLLER_AXIS_LEFTY: m_ey = axis(e.caxis.value); break;
            case SDL_CONTROLLER_AXIS_RIGHTX: m_rx = axis(e.caxis.value); break;
            case SDL_CONTROLLER_AXIS_RIGHTY: m_ry = axis(e.caxis.value); break;
            default: break;
            }
            break;
        default:
            break;
        }
    }
    step();
}

void Controller::press(const QString &name)
{
    if (m_list && !m_menu) {
        if (name == QLatin1String("confirm") || name == QLatin1String("back")) {
            key(name == QLatin1String("confirm") ? Qt::Key_Return : Qt::Key_Escape);
            setListMode(false);
        }
        return;
    }
    if (name == QLatin1String("confirm") && !m_menu) {
        if (!m_showCursor) {
            m_showCursor = true;
            emit cursorChanged();
        }
        click();
        emit tapped();
    }
    emit btn(name);
}

void Controller::script(const QString &caption)
{
    // Development: "ms:action[:a:b],..." — action = move:x:y, scroll:dx:dy, screenshot:file.png,
    // open:address, quit or a button (confirm, back, l, r, up, left, plus).
    for (const QString &step : caption.split(u',', Qt::SkipEmptyParts)) {
        const QStringList p = step.split(u':');
        QTimer::singleShot(p.value(0).toInt(), this, [this, p] {
            const QString action = p.value(1);
            if (action == QLatin1String("move")) {
                m_showCursor = true;
                moveTo(QPointF(p.value(2).toDouble(), p.value(3).toDouble()));
            } else if (action == QLatin1String("scroll")) {
                scroll(p.value(2).toDouble(), p.value(3).toDouble());
            } else if (action == QLatin1String("screenshot")) {
                if (m_win)
                    m_win->grabWindow().save(p.mid(2).join(u':'));
            } else if (action == QLatin1String("open")) {
                if (m_win)
                    QMetaObject::invokeMethod(m_win, "open", Q_ARG(QVariant, p.mid(2).join(u':')));
            } else if (action == QLatin1String("quit")) {
                QCoreApplication::quit();
            } else if (action == QLatin1String("above") || action == QLatin1String("below")) {
                if (m_list && !m_menu)
                    key(action == QLatin1String("below") ? Qt::Key_Down : Qt::Key_Up);
                else
                    emit btn(action);
            } else if (!m_isPaused) {
                press(action);
            }
        });
    }
}

void Controller::step()
{
    if (!m_win || m_isPaused)
        return;
    const bool list = m_list && !m_menu;
    if (m_menu || list) {
        // Choosing in the menu or the list: one step per press and repeat while
        // held.
        const int d = m_dy != 0 ? m_dy : (m_ey > 0.25 ? 1 : (m_ey < -0.25 ? -1 : 0));
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        bool step = false;
        if (d != m_menuDirection) {
            m_menuDirection = d;
            m_nextRepeat = now + 400;
            step = d != 0;
        } else if (d != 0 && now >= m_nextRepeat) {
            m_nextRepeat = now + 150;
            step = true;
        }
        if (step && list)
            key(d > 0 ? Qt::Key_Down : Qt::Key_Up);
        else if (step)
            emit btn(d > 0 ? QStringLiteral("below") : QStringLiteral("above"));
        return;
    }
    const qreal dt = intervalMs / 1000.0;
    // Speeds tuned for 1280×720: they grow with the screen.
    const qreal fitScale = qMax(1.0, qMin(m_win->width() / 1280.0, m_win->height() / 720.0));
    const qreal vx = (m_ex * maxSpeed + m_dx * dpadSpeed) * fitScale;
    const qreal vy = (m_ey * maxSpeed + m_dy * dpadSpeed) * fitScale;
    if (vx != 0 || vy != 0) {
        m_showCursor = true;
        moveTo(m_cursor + QPointF(vx * dt, vy * dt));
    }
    if (m_rx != 0 || m_ry != 0)
        scroll(m_rx * maxScroll * dt, m_ry * maxScroll * dt);
}

void Controller::moveTo(QPointF p)
{
    p.setX(qBound(0.0, p.x(), m_win->width() - 1.0));
    p.setY(qBound(0.0, p.y(), m_win->height() - 1.0));
    m_cursor = p;
    emit cursorChanged();
    m_synthetic = true;
    QMouseEvent moveFocus(QEvent::MouseMove, p, m_win->mapToGlobal(p), Qt::NoButton, Qt::NoButton, Qt::NoModifier,
                      QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_win, &moveFocus);
    m_synthetic = false;
}

void Controller::click()
{
    if (!m_win)
        return;
    const QPointF p = m_cursor, g = m_win->mapToGlobal(p);
    m_synthetic = true;
    QMouseEvent press(QEvent::MouseButtonPress, p, g, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier,
                        QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_win, &press);
    QMouseEvent release(QEvent::MouseButtonRelease, p, g, Qt::LeftButton, Qt::NoButton, Qt::NoModifier,
                       QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_win, &release);
    m_synthetic = false;
}

void Controller::scroll(qreal dx, qreal dy)
{
    if (!m_win)
        return;
    // Mouse wheel: 120 = one "notch", which scrolls the page about 100 px.
    const QPoint delta(qRound(-dx * 1.2), qRound(-dy * 1.2));
    if (delta.isNull())
        return;
    m_synthetic = true;
    QWheelEvent wheel(m_cursor, m_win->mapToGlobal(m_cursor), delta, delta, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase,
                     false, Qt::MouseEventSynthesizedByApplication, QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_win, &wheel);
    m_synthetic = false;
}

// --- TecladoShell -------------------------------------------------------------

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

bool ShellKeyboard::request(const QString &question, const QString &caption, bool password)
{
    QDBusConnection session = QDBusConnection::sessionBus();
    if (m_isOpen || !session.isConnected() || !session.interface()->isServiceRegistered(QStringLiteral("org.lblaunch.Shell")))
        return false;
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.lblaunch.Shell"), QStringLiteral("/Keyboard"),
                                              QStringLiteral("org.lblaunch.Keyboard"), QStringLiteral("PedirTexto"));
    msg << question << caption << password;
    // No short deadline: the person may take a while typing.
    auto *watcher = new QDBusPendingCallWatcher(session.asyncCall(msg, 30 * 60 * 1000), this);
    m_isOpen = true;
    emit isOpenChanged();
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *v) {
        v->deleteLater();
        m_isOpen = false;
        emit isOpenChanged();
        QDBusPendingReply<QString> r = *v;
        if (r.isError())
            emit cancelled();
        else
            emit answered(r.value());
    });
    return true;
}
