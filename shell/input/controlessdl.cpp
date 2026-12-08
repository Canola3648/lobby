#include "controlessdl.h"
#include "entrada.h"

#include <QLoggingCategory>
#include <SDL.h>

Q_LOGGING_CATEGORY(lcControles, "lblaunch.controles")

namespace {
constexpr int limiteAnalogico = 16000; // ~50% do curso
constexpr int intervaloLeituraMs = 8;

Entrada::Dispositivo familiaDe(SDL_GameController *c)
{
    switch (SDL_GameControllerGetType(c)) {
    case SDL_CONTROLLER_TYPE_XBOX360:
    case SDL_CONTROLLER_TYPE_XBOXONE:
        return Entrada::Xbox;
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5:
        return Entrada::PlayStation;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
        return Entrada::Nintendo;
    default:
        return Entrada::Generico;
    }
}

// Com SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS=0, A/B/X/Y do SDL são posições
// (baixo/direita/esquerda/cima) em qualquer controle.
bool botaoDe(Uint8 b, Entrada::Botao &saida)
{
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A: saida = Entrada::FaceBaixo; return true;
    case SDL_CONTROLLER_BUTTON_B: saida = Entrada::FaceDireita; return true;
    case SDL_CONTROLLER_BUTTON_X: saida = Entrada::FaceEsquerda; return true;
    case SDL_CONTROLLER_BUTTON_Y: saida = Entrada::FaceCima; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_UP: saida = Entrada::DirCima; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN: saida = Entrada::DirBaixo; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT: saida = Entrada::DirEsquerda; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: saida = Entrada::DirDireita; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: saida = Entrada::BotaoL; return true;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: saida = Entrada::BotaoR; return true;
    case SDL_CONTROLLER_BUTTON_START: saida = Entrada::BotaoMais; return true;
    case SDL_CONTROLLER_BUTTON_BACK: saida = Entrada::BotaoMenos; return true;
    case SDL_CONTROLLER_BUTTON_GUIDE: saida = Entrada::BotaoHome; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK: saida = Entrada::BotaoLS; return true;
    case SDL_CONTROLLER_BUTTON_MISC1: saida = Entrada::BotaoCaptura; return true;
    default: return false;
    }
}
} // namespace

ControlesSdl::ControlesSdl(Entrada *entrada, QObject *parent)
    : QObject(parent)
    , m_entrada(entrada)
{
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        qCWarning(lcControles) << "SDL não iniciou, controles desativados:" << SDL_GetError();
        return;
    }
    m_iniciado = true;
    // Vibrar (Procurar controles) e número do jogador (luzes, onde houver).
    connect(m_entrada, &Entrada::vibracaoPedida, this, [this](int id, int ms) {
        if (auto it = m_controles.constFind(id); it != m_controles.cend())
            SDL_GameControllerRumble(it->ponteiro, 0xC000, 0xC000, Uint32(ms));
    });
    connect(m_entrada, &Entrada::ordemMudou, this, [this] {
        for (auto it = m_controles.cbegin(); it != m_controles.cend(); ++it)
            SDL_GameControllerSetPlayerIndex(it->ponteiro, m_entrada->jogador(it.key()) - 1);
    });
    // Controles já conectados chegam como SDL_CONTROLLERDEVICEADDED na primeira leitura.
    connect(&m_leitura, &QTimer::timeout, this, &ControlesSdl::ler);
    m_leitura.start(intervaloLeituraMs);
}

ControlesSdl::~ControlesSdl()
{
    for (const auto &c : std::as_const(m_controles))
        SDL_GameControllerClose(c.ponteiro);
    if (m_iniciado)
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}

void ControlesSdl::ler()
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:
            abrir(e.cdevice.which);
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            fechar(e.cdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            Entrada::Botao b;
            if (botaoDe(e.cbutton.button, b))
                m_entrada->botaoControle(e.cbutton.which, b, e.type == SDL_CONTROLLERBUTTONDOWN);
            break;
        }
        case SDL_CONTROLLERAXISMOTION:
            eixo(e.caxis.which, e.caxis.axis, e.caxis.value);
            break;
        default:
            break;
        }
    }
}

void ControlesSdl::abrir(int indice)
{
    SDL_GameController *c = SDL_GameControllerOpen(indice);
    if (!c) {
        qCWarning(lcControles) << "não abriu o controle" << indice << SDL_GetError();
        return;
    }
    const int instancia = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
    if (m_controles.contains(instancia)) {
        SDL_GameControllerClose(c);
        return;
    }
    m_controles.insert(instancia, Controle{c});
    const auto familia = familiaDe(c);
    qCInfo(lcControles) << "controle conectado:" << SDL_GameControllerName(c) << "família" << familia;
    m_entrada->conectarControle(instancia, familia, QString::fromUtf8(SDL_GameControllerName(c)));
}

void ControlesSdl::fechar(int instancia)
{
    auto it = m_controles.find(instancia);
    if (it == m_controles.end())
        return;
    SDL_GameControllerClose(it->ponteiro);
    m_controles.erase(it);
    qCInfo(lcControles) << "controle desconectado:" << instancia;
    m_entrada->desconectarControle(instancia);
}

void ControlesSdl::eixo(int instancia, int eixo, int valor)
{
    auto it = m_controles.find(instancia);
    if (it == m_controles.end())
        return;
    const int dir = valor > limiteAnalogico ? 1 : valor < -limiteAnalogico ? -1 : 0;
    int *atual = nullptr;
    Entrada::Botao negativo, positivo;
    if (eixo == SDL_CONTROLLER_AXIS_LEFTX) {
        atual = &it->eixoX;
        negativo = Entrada::DirEsquerda;
        positivo = Entrada::DirDireita;
    } else if (eixo == SDL_CONTROLLER_AXIS_LEFTY) {
        atual = &it->eixoY;
        negativo = Entrada::DirCima;
        positivo = Entrada::DirBaixo;
    } else {
        return;
    }
    if (dir == *atual)
        return;
    if (*atual != 0)
        m_entrada->botaoControle(instancia, *atual < 0 ? negativo : positivo, false);
    *atual = dir;
    if (dir != 0)
        m_entrada->botaoControle(instancia, dir < 0 ? negativo : positivo, true);
}
