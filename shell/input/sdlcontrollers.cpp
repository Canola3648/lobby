#include "sdlcontrollers.h"
#include "input.h"

#include <QLoggingCategory>
#include <SDL.h>

Q_LOGGING_CATEGORY(lcControllers, "lblaunch.controllers")

namespace {
constexpr int stickLimit = 16000; // ~50% of the travel
constexpr int readIntervalMs = 8;

Input::Device familyOf(SDL_GameController *c)
{
    switch (SDL_GameControllerGetType(c)) {
    case SDL_CONTROLLER_TYPE_XBOX360:
    case SDL_CONTROLLER_TYPE_XBOXONE:
        return Input::Xbox;
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5:
        return Input::PlayStation;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return Input::Nintendo;
    default:
        return Input::Generic;
    }
}

// With SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS=0, SDL's A/B/X/Y are positions
// (bottom/right/left/top) on any controller.
bool buttonOf(Uint8 b, Input::Button &output)
{
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A: output = Input::FaceDown; return true;
    case SDL_CONTROLLER_BUTTON_B: output = Input::FaceRight; return true;
    case SDL_CONTROLLER_BUTTON_X: output = Input::FaceLeft; return true;
    case SDL_CONTROLLER_BUTTON_Y: output = Input::FaceUp; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: output = Input::DpadUp; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: output = Input::DpadDown; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: output = Input::DpadLeft; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: output = Input::DpadRight; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: output = Input::LButton; return true;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: output = Input::RButton; return true;
    case SDL_CONTROLLER_BUTTON_START: output = Input::PlusButton; return true;
    case SDL_CONTROLLER_BUTTON_BACK: output = Input::MinusButton; return true;
    case SDL_CONTROLLER_BUTTON_GUIDE: output = Input::HomeButton; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK: output = Input::LsButton; return true;
    case SDL_CONTROLLER_BUTTON_MISC1: output = Input::CaptureButton; return true;
    default: return false;
    }
}
} // namespace

SdlControllers::SdlControllers(Input *input, QObject *parent)
    : QObject(parent)
    , m_input(input)
{
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        qCWarning(lcControllers) << "SDL did not start, controllers disabled:" << SDL_GetError();
        return;
    }
    m_isStarted = true;
    // Vibrate (Find controllers) and player number (lights, where available).
    connect(m_input, &Input::requestedVibration, this, [this](int id, int ms) {
        if (auto it = m_controllers.constFind(id); it != m_controllers.cend())
            SDL_GameControllerRumble(it->pointer, 0xC000, 0xC000, Uint32(ms));
    });
    connect(m_input, &Input::orderChanged, this, [this] {
        for (auto it = m_controllers.cbegin(); it != m_controllers.cend(); ++it)
            SDL_GameControllerSetPlayerIndex(it->pointer, m_input->player(it.key()) - 1);
    });
    // Controllers already connected arrive as SDL_CONTROLLERDEVICEADDED on the first
    // read.
    connect(&m_reading, &QTimer::timeout, this, &SdlControllers::read);
    m_reading.start(readIntervalMs);
}

SdlControllers::~SdlControllers()
{
    for (const auto &c : std::as_const(m_controllers))
        SDL_GameControllerClose(c.pointer);
    if (m_isStarted)
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}

void SdlControllers::read()
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:
            open(e.cdevice.which);
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            close(e.cdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            Input::Button b;
            if (buttonOf(e.cbutton.button, b))
                m_input->controllerButton(e.cbutton.which, b, e.type == SDL_CONTROLLERBUTTONDOWN);
            break;
        }
        case SDL_CONTROLLERAXISMOTION:
            axis(e.caxis.which, e.caxis.axis, e.caxis.value);
            break;
        default:
            break;
        }
    }
}

void SdlControllers::open(int idx)
{
    SDL_GameController *c = SDL_GameControllerOpen(idx);
    if (!c) {
        qCWarning(lcControllers) << "could not open the controller" << idx << SDL_GetError();
        return;
    }
    const int instance = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
    if (m_controllers.contains(instance)) {
        SDL_GameControllerClose(c);
        return;
    }
    m_controllers.insert(instance, Controller{c});
    const auto family = familyOf(c);
    qCInfo(lcControllers) << "controller connected:" << SDL_GameControllerName(c) << "family" << family;
    m_input->connectController(instance, family, QString::fromUtf8(SDL_GameControllerName(c)));
}

void SdlControllers::close(int instance)
{
    auto it = m_controllers.find(instance);
    if (it == m_controllers.end())
        return;
    SDL_GameControllerClose(it->pointer);
    m_controllers.erase(it);
    qCInfo(lcControllers) << "controller disconnected:" << instance;
    m_input->disconnectController(instance);
}

void SdlControllers::axis(int instance, int axis, int value)
{
    auto it = m_controllers.find(instance);
    if (it == m_controllers.end())
        return;
    const int dir = value > stickLimit ? 1 : value < -stickLimit ? -1 : 0;
    int *current = nullptr;
    Input::Button negative, positive;
    if (axis == SDL_CONTROLLER_AXIS_LEFTX) {
        current = &it->axisX;
        negative = Input::DpadLeft;
        positive = Input::DpadRight;
    } else if (axis == SDL_CONTROLLER_AXIS_LEFTY) {
        current = &it->axisY;
        negative = Input::DpadUp;
        positive = Input::DpadDown;
    } else {
        return;
    }
    if (dir == *current)
        return;
    if (*current != 0)
        m_input->controllerButton(instance, *current < 0 ? negative : positive, false);
    *current = dir;
    if (dir != 0)
        m_input->controllerButton(instance, dir < 0 ? negative : positive, true);
}
