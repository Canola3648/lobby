#include "controle.h"

#include <QGuiApplication>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QQuickWindow>
#include <QWheelEvent>
#include <QtMath>

#include <SDL.h>

namespace {
constexpr int intervaloMs = 8;
constexpr qreal zonaMorta = 0.18;
constexpr qreal velocidadeMax = 1400.0; // px/s com o analógico no fim
constexpr qreal velocidadeDirecional = 600.0;
constexpr qreal rolagemMax = 2400.0;    // px/s

qreal eixo(Sint16 v)
{
    const qreal x = qBound(-1.0, v / 32767.0, 1.0);
    if (qAbs(x) < zonaMorta)
        return 0;
    // Curva: preciso perto do centro, rápido no fim.
    const qreal t = (qAbs(x) - zonaMorta) / (1.0 - zonaMorta);
    return std::copysign(t * t, x);
}
} // namespace

Controle::Controle(QObject *parent)
    : QObject(parent)
{
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0) {
        qWarning("lblaunch-browser: SDL não iniciou, sem controle: %s", SDL_GetError());
        return;
    }
    connect(&m_leitura, &QTimer::timeout, this, &Controle::ler);
    m_leitura.start(intervaloMs);
}

Controle::~Controle()
{
    for (auto *c : std::as_const(m_controles))
        SDL_GameControllerClose(c);
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}

void Controle::setJanela(QQuickWindow *janela)
{
    m_janela = janela;
    m_cursor = QPointF(janela->width() / 2.0, janela->height() / 2.0);
    janela->installEventFilter(this);
    emit cursorChanged();
}

QVariantMap Controle::rotulos() const
{
    // Posição → rótulo impresso no controle.
    if (m_nintendo)
        return { { QStringLiteral("confirmar"), QStringLiteral("A") }, { QStringLiteral("voltar"), QStringLiteral("B") },
                 { QStringLiteral("cima"), QStringLiteral("X") }, { QStringLiteral("esquerda"), QStringLiteral("Y") },
                 { QStringLiteral("mais"), QStringLiteral("+") } };
    return { { QStringLiteral("confirmar"), QStringLiteral("A") }, { QStringLiteral("voltar"), QStringLiteral("B") },
             { QStringLiteral("cima"), QStringLiteral("Y") }, { QStringLiteral("esquerda"), QStringLiteral("X") },
             { QStringLiteral("mais"), QStringLiteral("≡") } };
}

void Controle::setPausado(bool p)
{
    if (m_pausado == p)
        return;
    m_pausado = p;
    m_ex = m_ey = m_rx = m_ry = 0;
    m_dx = m_dy = 0;
    emit pausadoChanged();
}

bool Controle::eventFilter(QObject *obj, QEvent *evento)
{
    // Mouse de verdade: esconde o cursor do controle e segue o mouse.
    if (!m_sintetico && evento->type() == QEvent::MouseMove) {
        m_cursor = static_cast<QMouseEvent *>(evento)->position();
        if (m_cursorVisivel) {
            m_cursorVisivel = false;
            emit cursorChanged();
        }
    }
    return QObject::eventFilter(obj, evento);
}

void Controle::ler()
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:
            if (auto *c = SDL_GameControllerOpen(e.cdevice.which)) {
                m_controles.insert(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c)), c);
                const auto tipo = SDL_GameControllerGetType(c);
                m_nintendo = tipo == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO || tipo == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR
                    || tipo == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT || tipo == SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT;
                emit conectadoChanged();
            }
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (auto *c = m_controles.take(e.cdevice.which)) {
                SDL_GameControllerClose(c);
                emit conectadoChanged();
            }
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            if (m_pausado)
                break;
            const bool aperto = e.type == SDL_CONTROLLERBUTTONDOWN;
            const auto b = SDL_GameControllerButton(e.cbutton.button);
            // Direcional: move o cursor enquanto segurado.
            if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
                m_dx = aperto ? (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? -1 : 1) : 0;
            if (b == SDL_CONTROLLER_BUTTON_DPAD_UP || b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)
                m_dy = aperto ? (b == SDL_CONTROLLER_BUTTON_DPAD_UP ? -1 : 1) : 0;
            if (!aperto)
                break;
            // A/B do SDL são posições (baixo/direita). Nintendo confirma à direita.
            const bool baixo = b == SDL_CONTROLLER_BUTTON_A, direita = b == SDL_CONTROLLER_BUTTON_B;
            if ((baixo && !m_nintendo) || (direita && m_nintendo)) {
                if (!m_cursorVisivel) {
                    m_cursorVisivel = true;
                    emit cursorChanged();
                    break; // o primeiro A só mostra o cursor
                }
                clicar();
                emit clicou();
                emit botao(QStringLiteral("confirmar"));
            } else if (baixo || direita) {
                emit botao(QStringLiteral("voltar"));
            } else if (b == SDL_CONTROLLER_BUTTON_Y) {
                emit botao(QStringLiteral("cima"));
            } else if (b == SDL_CONTROLLER_BUTTON_X) {
                emit botao(QStringLiteral("esquerda"));
            } else if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {
                emit botao(QStringLiteral("l"));
            } else if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) {
                emit botao(QStringLiteral("r"));
            } else if (b == SDL_CONTROLLER_BUTTON_START) {
                emit botao(QStringLiteral("mais"));
            }
            break;
        }
        case SDL_CONTROLLERAXISMOTION:
            if (m_pausado)
                break;
            switch (e.caxis.axis) {
            case SDL_CONTROLLER_AXIS_LEFTX: m_ex = eixo(e.caxis.value); break;
            case SDL_CONTROLLER_AXIS_LEFTY: m_ey = eixo(e.caxis.value); break;
            case SDL_CONTROLLER_AXIS_RIGHTX: m_rx = eixo(e.caxis.value); break;
            case SDL_CONTROLLER_AXIS_RIGHTY: m_ry = eixo(e.caxis.value); break;
            default: break;
            }
            break;
        default:
            break;
        }
    }
    passo();
}

void Controle::passo()
{
    if (!m_janela || m_pausado)
        return;
    const qreal dt = intervaloMs / 1000.0;
    const qreal vx = m_ex * velocidadeMax + m_dx * velocidadeDirecional;
    const qreal vy = m_ey * velocidadeMax + m_dy * velocidadeDirecional;
    if (vx != 0 || vy != 0) {
        m_cursorVisivel = true;
        moverPara(m_cursor + QPointF(vx * dt, vy * dt));
    }
    if (m_rx != 0 || m_ry != 0)
        rolar(m_rx * rolagemMax * dt, m_ry * rolagemMax * dt);
}

void Controle::moverPara(QPointF p)
{
    p.setX(qBound(0.0, p.x(), m_janela->width() - 1.0));
    p.setY(qBound(0.0, p.y(), m_janela->height() - 1.0));
    m_cursor = p;
    emit cursorChanged();
    m_sintetico = true;
    QMouseEvent mover(QEvent::MouseMove, p, m_janela->mapToGlobal(p), Qt::NoButton, Qt::NoButton, Qt::NoModifier,
                      QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_janela, &mover);
    m_sintetico = false;
}

void Controle::clicar()
{
    if (!m_janela)
        return;
    const QPointF p = m_cursor, g = m_janela->mapToGlobal(p);
    m_sintetico = true;
    QMouseEvent apertar(QEvent::MouseButtonPress, p, g, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier,
                        QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_janela, &apertar);
    QMouseEvent soltar(QEvent::MouseButtonRelease, p, g, Qt::LeftButton, Qt::NoButton, Qt::NoModifier,
                       QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_janela, &soltar);
    m_sintetico = false;
}

void Controle::rolar(qreal dx, qreal dy)
{
    if (!m_janela)
        return;
    // Roda do mouse: 120 = um "clique", que a página rola uns 100 px.
    const QPoint delta(qRound(-dx * 1.2), qRound(-dy * 1.2));
    if (delta.isNull())
        return;
    m_sintetico = true;
    QWheelEvent roda(m_cursor, m_janela->mapToGlobal(m_cursor), delta, delta, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase,
                     false, Qt::MouseEventSynthesizedByApplication, QPointingDevice::primaryPointingDevice());
    QGuiApplication::sendEvent(m_janela, &roda);
    m_sintetico = false;
}

// --- TecladoShell -------------------------------------------------------------

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

bool TecladoShell::pedir(const QString &pergunta, const QString &texto, bool senha)
{
    QDBusConnection sessao = QDBusConnection::sessionBus();
    if (m_aberto || !sessao.isConnected() || !sessao.interface()->isServiceRegistered(QStringLiteral("org.lblaunch.Shell")))
        return false;
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.lblaunch.Shell"), QStringLiteral("/Teclado"),
                                              QStringLiteral("org.lblaunch.Teclado"), QStringLiteral("PedirTexto"));
    msg << pergunta << texto << senha;
    // Sem prazo curto: a pessoa pode demorar digitando.
    auto *vigia = new QDBusPendingCallWatcher(sessao.asyncCall(msg, 30 * 60 * 1000), this);
    m_aberto = true;
    emit abertoChanged();
    connect(vigia, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *v) {
        v->deleteLater();
        m_aberto = false;
        emit abertoChanged();
        QDBusPendingReply<QString> r = *v;
        if (r.isError())
            emit cancelado();
        else
            emit respondido(r.value());
    });
    return true;
}
