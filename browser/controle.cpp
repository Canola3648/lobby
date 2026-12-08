#include "controle.h"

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
    // Layout forçado em Controles e sensores (mesma configuração do shell).
    m_layoutForcado = QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch"))
                          .value(QStringLiteral("controles/layout"), 0).toInt();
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
    // Rótulo de cada posição (baixo, direita, esquerda, cima) pela família,
    // como no rodapé do shell; confirmar/voltar seguem o layout.
    const Familia f = m_familias.value(m_ultimo, m_familias.isEmpty() ? Generico : m_familias.cbegin().value());
    QString baixo = QStringLiteral("A"), direita = QStringLiteral("B"), esquerda = QStringLiteral("X"), cima = QStringLiteral("Y");
    QString mais = QStringLiteral("≡"), l = QStringLiteral("L"), r = QStringLiteral("R");
    if (f == PlayStation) {
        baixo = QStringLiteral("✕"); direita = QStringLiteral("○"); esquerda = QStringLiteral("□"); cima = QStringLiteral("△");
        mais = QStringLiteral("OPT"); l = QStringLiteral("L1"); r = QStringLiteral("R1");
    } else if (f == Nintendo) {
        baixo = QStringLiteral("B"); direita = QStringLiteral("A"); esquerda = QStringLiteral("Y"); cima = QStringLiteral("X");
        mais = QStringLiteral("+");
    } else if (f == Xbox) {
        l = QStringLiteral("LB"); r = QStringLiteral("RB");
    }
    const bool aDireita = confirmaADireita(m_ultimo);
    return { { QStringLiteral("confirmar"), aDireita ? direita : baixo }, { QStringLiteral("voltar"), aDireita ? baixo : direita },
             { QStringLiteral("cima"), cima }, { QStringLiteral("esquerda"), esquerda }, { QStringLiteral("mais"), mais },
             { QStringLiteral("l"), l }, { QStringLiteral("r"), r } };
}

bool Controle::confirmaADireita(int instancia) const
{
    if (m_layoutForcado == 1)
        return false;
    if (m_layoutForcado == 2)
        return true;
    return m_familias.value(instancia, Generico) == Nintendo;
}

void Controle::zerarEixos()
{
    m_ex = m_ey = m_rx = m_ry = 0;
    m_dx = m_dy = 0;
    m_direcaoMenu = 0;
}

void Controle::tecla(int codigo)
{
    if (!m_janela)
        return;
    QKeyEvent apertar(QEvent::KeyPress, codigo, Qt::NoModifier);
    QGuiApplication::sendEvent(m_janela, &apertar);
    QKeyEvent soltar(QEvent::KeyRelease, codigo, Qt::NoModifier);
    QGuiApplication::sendEvent(m_janela, &soltar);
}

void Controle::setModoLista(bool l)
{
    if (m_lista == l)
        return;
    m_lista = l;
    zerarEixos();
    emit modoListaChanged();
}

void Controle::setModoMenu(bool m)
{
    if (m_menu == m)
        return;
    m_menu = m;
    zerarEixos();
    emit modoMenuChanged();
}

void Controle::setPausado(bool p)
{
    if (m_pausado == p)
        return;
    m_pausado = p;
    zerarEixos();
    emit pausadoChanged();
}

bool Controle::eventFilter(QObject *obj, QEvent *evento)
{
    // Clique do mouse de verdade: a lista se resolve pelo mouse.
    if (!m_sintetico && evento->type() == QEvent::MouseButtonPress)
        setModoLista(false);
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
                const int id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(c));
                m_controles.insert(id, c);
                Familia f = Generico;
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
                m_familias.insert(id, f);
                if (m_ultimo < 0)
                    m_ultimo = id;
                // Com controle, o cursor aparece logo (o mouse de verdade esconde).
                m_cursorVisivel = true;
                emit cursorChanged();
                emit conectadoChanged();
            }
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            if (auto *c = m_controles.take(e.cdevice.which)) {
                SDL_GameControllerClose(c);
                m_familias.remove(e.cdevice.which);
                if (m_ultimo == e.cdevice.which)
                    m_ultimo = m_controles.isEmpty() ? -1 : m_controles.cbegin().key();
                if (m_controles.isEmpty() && m_cursorVisivel) {
                    m_cursorVisivel = false;
                    emit cursorChanged();
                }
                emit conectadoChanged();
            }
            break;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            if (m_pausado)
                break;
            const bool aperto = e.type == SDL_CONTROLLERBUTTONDOWN;
            const auto b = SDL_GameControllerButton(e.cbutton.button);
            // Cada controle segue o próprio padrão; os rótulos seguem o último usado.
            if (aperto && e.cbutton.which != m_ultimo) {
                m_ultimo = e.cbutton.which;
                emit conectadoChanged();
            }
            // Direcional: move o cursor enquanto segurado.
            if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
                m_dx = aperto ? (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? -1 : 1) : 0;
            if (b == SDL_CONTROLLER_BUTTON_DPAD_UP || b == SDL_CONTROLLER_BUTTON_DPAD_DOWN)
                m_dy = aperto ? (b == SDL_CONTROLLER_BUTTON_DPAD_UP ? -1 : 1) : 0;
            if (!aperto)
                break;
            // A/B do SDL são posições (baixo/direita). Nintendo confirma à direita.
            const bool baixo = b == SDL_CONTROLLER_BUTTON_A, direita = b == SDL_CONTROLLER_BUTTON_B;
            const bool aDireita = confirmaADireita(e.cbutton.which);
            if ((baixo && !aDireita) || (direita && aDireita))
                apertar(QStringLiteral("confirmar"));
            else if (baixo || direita)
                apertar(QStringLiteral("voltar"));
            else if (b == SDL_CONTROLLER_BUTTON_Y)
                apertar(QStringLiteral("cima"));
            else if (b == SDL_CONTROLLER_BUTTON_X)
                apertar(QStringLiteral("esquerda"));
            else if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER)
                apertar(QStringLiteral("l"));
            else if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
                apertar(QStringLiteral("r"));
            else if (b == SDL_CONTROLLER_BUTTON_START)
                apertar(QStringLiteral("mais"));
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

void Controle::apertar(const QString &nome)
{
    if (m_lista && !m_menu) {
        if (nome == QLatin1String("confirmar") || nome == QLatin1String("voltar")) {
            tecla(nome == QLatin1String("confirmar") ? Qt::Key_Return : Qt::Key_Escape);
            setModoLista(false);
        }
        return;
    }
    if (nome == QLatin1String("confirmar") && !m_menu) {
        if (!m_cursorVisivel) {
            m_cursorVisivel = true;
            emit cursorChanged();
        }
        clicar();
        emit clicou();
    }
    emit botao(nome);
}

void Controle::roteiro(const QString &texto)
{
    // Desenvolvimento: "ms:acao[:a:b],..." — acao = mover:x:y, rolar:dx:dy,
    // captura:arquivo.png, abrir:endereço, sair ou um botão (confirmar, voltar, l, r, cima, esquerda, mais).
    for (const QString &passo : texto.split(u',', Qt::SkipEmptyParts)) {
        const QStringList p = passo.split(u':');
        QTimer::singleShot(p.value(0).toInt(), this, [this, p] {
            const QString acao = p.value(1);
            if (acao == QLatin1String("mover")) {
                m_cursorVisivel = true;
                moverPara(QPointF(p.value(2).toDouble(), p.value(3).toDouble()));
            } else if (acao == QLatin1String("rolar")) {
                rolar(p.value(2).toDouble(), p.value(3).toDouble());
            } else if (acao == QLatin1String("captura")) {
                if (m_janela)
                    m_janela->grabWindow().save(p.mid(2).join(u':'));
            } else if (acao == QLatin1String("abrir")) {
                if (m_janela)
                    QMetaObject::invokeMethod(m_janela, "abrir", Q_ARG(QVariant, p.mid(2).join(u':')));
            } else if (acao == QLatin1String("sair")) {
                QCoreApplication::quit();
            } else if (acao == QLatin1String("acima") || acao == QLatin1String("abaixo")) {
                if (m_lista && !m_menu)
                    tecla(acao == QLatin1String("abaixo") ? Qt::Key_Down : Qt::Key_Up);
                else
                    emit botao(acao);
            } else if (!m_pausado) {
                apertar(acao);
            }
        });
    }
}

void Controle::passo()
{
    if (!m_janela || m_pausado)
        return;
    const bool lista = m_lista && !m_menu;
    if (m_menu || lista) {
        // Escolha no menu ou na lista: um passo ao apertar e repetição ao segurar.
        const int d = m_dy != 0 ? m_dy : (m_ey > 0.25 ? 1 : (m_ey < -0.25 ? -1 : 0));
        const qint64 agora = QDateTime::currentMSecsSinceEpoch();
        bool passo = false;
        if (d != m_direcaoMenu) {
            m_direcaoMenu = d;
            m_proximaRepeticao = agora + 400;
            passo = d != 0;
        } else if (d != 0 && agora >= m_proximaRepeticao) {
            m_proximaRepeticao = agora + 150;
            passo = true;
        }
        if (passo && lista)
            tecla(d > 0 ? Qt::Key_Down : Qt::Key_Up);
        else if (passo)
            emit botao(d > 0 ? QStringLiteral("abaixo") : QStringLiteral("acima"));
        return;
    }
    const qreal dt = intervaloMs / 1000.0;
    // Velocidades pensadas para 1280×720: crescem com a tela.
    const qreal escala = qMax(1.0, qMin(m_janela->width() / 1280.0, m_janela->height() / 720.0));
    const qreal vx = (m_ex * velocidadeMax + m_dx * velocidadeDirecional) * escala;
    const qreal vy = (m_ey * velocidadeMax + m_dy * velocidadeDirecional) * escala;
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
