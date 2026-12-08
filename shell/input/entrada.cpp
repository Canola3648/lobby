#include "entrada.h"

#include <QCursor>
#include <QGuiApplication>
#include <QInputMethodQueryEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QQmlEngine>
#include <QWindow>

namespace {
constexpr int atrasoRepeticaoMs = 400;
constexpr int intervaloRepeticaoMs = 110;

Entrada::Layout layoutEfetivo(Entrada::Dispositivo familia, Entrada::Layout forcado)
{
    if (forcado != Entrada::LayoutAuto)
        return forcado;
    return familia == Entrada::Nintendo ? Entrada::ConfirmaADireita : Entrada::ConfirmaEmBaixo;
}

// Rótulo de cada posição física, por família de controle.
QString rotulo(Entrada::Dispositivo d, Entrada::Botao b)
{
    using E = Entrada;
    switch (d) {
    case E::PlayStation:
        switch (b) {
        case E::FaceBaixo: return QStringLiteral("✕");
        case E::FaceDireita: return QStringLiteral("○");
        case E::FaceEsquerda: return QStringLiteral("□");
        case E::FaceCima: return QStringLiteral("△");
        case E::BotaoMais: return QStringLiteral("OPT");
        case E::BotaoL: return QStringLiteral("L1");
        case E::BotaoR: return QStringLiteral("R1");
        case E::BotaoLS: return QStringLiteral("L3");
        default: break;
        }
        break;
    case E::Nintendo:
        switch (b) {
        case E::FaceBaixo: return QStringLiteral("B");
        case E::FaceDireita: return QStringLiteral("A");
        case E::FaceEsquerda: return QStringLiteral("Y");
        case E::FaceCima: return QStringLiteral("X");
        case E::BotaoMais: return QStringLiteral("+");
        case E::BotaoL: return QStringLiteral("L");
        case E::BotaoR: return QStringLiteral("R");
        case E::BotaoLS: return QStringLiteral("LS");
        default: break;
        }
        break;
    default: // Xbox, genérico e portátil seguem o padrão Xbox.
        switch (b) {
        case E::FaceBaixo: return QStringLiteral("A");
        case E::FaceDireita: return QStringLiteral("B");
        case E::FaceEsquerda: return QStringLiteral("X");
        case E::FaceCima: return QStringLiteral("Y");
        case E::BotaoMais: return QStringLiteral("≡");
        case E::BotaoL: return d == E::Xbox ? QStringLiteral("LB") : QStringLiteral("L");
        case E::BotaoR: return d == E::Xbox ? QStringLiteral("RB") : QStringLiteral("R");
        case E::BotaoLS: return QStringLiteral("LS");
        default: break;
        }
    }
    return {};
}
} // namespace

Entrada::Entrada(QObject *parent)
    : QObject(parent)
{
    m_repeticao.setSingleShot(false);
    connect(&m_repeticao, &QTimer::timeout, this, &Entrada::repetirDirecao);

    m_esconderCursor.setSingleShot(true);
    m_esconderCursor.setInterval(5000);
    connect(&m_esconderCursor, &QTimer::timeout, this, [this] { definirCursorVisivel(false); });
}

void Entrada::definirCursorVisivel(bool visivel)
{
    if (visivel == m_cursorVisivel)
        return;
    m_cursorVisivel = visivel;
    // O cursor em branco vale para todas as janelas do shell (no eglfs, esconde o do KMS).
    if (visivel)
        QGuiApplication::restoreOverrideCursor();
    else
        QGuiApplication::setOverrideCursor(QCursor(Qt::BlankCursor));
    emit cursorVisivelChanged();
}

Entrada *Entrada::instancia()
{
    static Entrada *unica = [] {
        auto *e = new Entrada(qApp);
        qApp->installEventFilter(e);
        e->m_esconderCursor.start();
        return e;
    }();
    return unica;
}

Entrada *Entrada::create(QQmlEngine *, QJSEngine *)
{
    auto *e = instancia();
    QJSEngine::setObjectOwnership(e, QJSEngine::CppOwnership);
    return e;
}

Entrada::Acao Entrada::acaoDoBotao(Dispositivo familia, Botao botao, Layout layout)
{
    const bool aDireita = layoutEfetivo(familia, layout) == ConfirmaADireita;
    switch (botao) {
    case FaceBaixo: return aDireita ? Voltar : Confirmar;
    case FaceDireita: return aDireita ? Confirmar : Voltar;
    case FaceCima: return AcaoX;
    case FaceEsquerda: return AcaoY;
    case DirCima: return Cima;
    case DirBaixo: return Baixo;
    case DirEsquerda: return Esquerda;
    case DirDireita: return Direita;
    case BotaoL: return L;
    case BotaoR: return R;
    case BotaoMais: return Mais;
    case BotaoMenos: return Menos;
    case BotaoHome: return Home;
    case BotaoLS: return AnalogicoEsq;
    }
    return Nenhuma;
}

QString Entrada::glifo(Dispositivo dispositivo, Acao acao, Layout layout)
{
    if (dispositivo == Teclado) {
        switch (acao) {
        case Confirmar: return QStringLiteral("Enter");
        case Voltar: return QStringLiteral("Esc");
        case AcaoX: return QStringLiteral("F1");
        case AcaoY: return QStringLiteral("F2");
        case Mais: return QStringLiteral("F3");
        case L: return QStringLiteral("PgUp");
        case R: return QStringLiteral("PgDn");
        case AnalogicoEsq: return QStringLiteral("Shift");
        default: return {};
        }
    }
    // O glifo é o rótulo do botão físico que dispara a ação nesse controle.
    for (int b = FaceBaixo; b <= BotaoLS; ++b) {
        if (acaoDoBotao(dispositivo, Botao(b), layout) == acao)
            return rotulo(dispositivo, Botao(b));
    }
    return {};
}

QString Entrada::nomeDispositivo() const
{
    switch (m_dispositivo) {
    case Teclado: return QStringLiteral("teclado");
    case Generico: return QStringLiteral("generico");
    case Xbox: return QStringLiteral("xbox");
    case PlayStation: return QStringLiteral("playstation");
    case Nintendo: return QStringLiteral("nintendo");
    case Portatil: return QStringLiteral("portatil");
    }
    return {};
}

void Entrada::setLayoutForcado(Layout layout)
{
    if (layout == m_layout)
        return;
    m_layout = layout;
    emit layoutForcadoChanged();
    emit glifosChanged();
}

QVariantMap Entrada::glifos() const
{
    return {
        {QStringLiteral("A"), glifo(m_dispositivo, Confirmar, m_layout)},
        {QStringLiteral("B"), glifo(m_dispositivo, Voltar, m_layout)},
        {QStringLiteral("X"), glifo(m_dispositivo, AcaoX, m_layout)},
        {QStringLiteral("Y"), glifo(m_dispositivo, AcaoY, m_layout)},
        {QStringLiteral("+"), glifo(m_dispositivo, Mais, m_layout)},
        {QStringLiteral("L"), glifo(m_dispositivo, L, m_layout)},
        {QStringLiteral("R"), glifo(m_dispositivo, R, m_layout)},
        {QStringLiteral("LS"), glifo(m_dispositivo, AnalogicoEsq, m_layout)},
    };
}

void Entrada::conectarControle(int id, Dispositivo familia)
{
    if (familia == Teclado)
        familia = Generico;
    m_controles.insert(id, familia);
    // Com vários controles, o rodapé mostra o que deu o último comando.
    // Conectar também conta como comando: quem acabou de pegar o controle quer usá-lo.
    m_ultimoControle = id;
    emit controlesChanged();
    atualizarDispositivo();
}

void Entrada::desconectarControle(int id)
{
    if (!m_controles.remove(id))
        return;
    if (m_controleSegurando == id) {
        m_repeticao.stop();
        m_direcaoSegurada = Nenhuma;
        m_controleSegurando = -1;
    }
    if (m_ultimoControle == id)
        m_ultimoControle = m_controles.isEmpty() ? -1 : m_controles.keyBegin().operator*();
    emit controlesChanged();
    atualizarDispositivo();
}

void Entrada::botaoControle(int id, Botao botao, bool pressionado)
{
    if (!m_controles.contains(id))
        return;
    const Acao acao = acaoDoBotao(m_controles.value(id), botao, m_layout);
    const bool direcao = acao == Cima || acao == Baixo || acao == Esquerda || acao == Direita;

    if (!pressionado) {
        if (direcao && acao == m_direcaoSegurada && id == m_controleSegurando) {
            m_repeticao.stop();
            m_direcaoSegurada = Nenhuma;
        }
        return;
    }

    if (m_ultimoControle != id) {
        m_ultimoControle = id;
        atualizarDispositivo();
    }
    if (direcao) {
        m_direcaoSegurada = acao;
        m_controleSegurando = id;
        m_repeticao.start(atrasoRepeticaoMs);
    }
    acionar(acao);
}

void Entrada::acionar(Acao acao)
{
    if (acao != Nenhuma) {
        emit atividade();
        emit acionada(acao);
    }
}

void Entrada::repetirDirecao()
{
    if (m_direcaoSegurada == Nenhuma) {
        m_repeticao.stop();
        return;
    }
    m_repeticao.setInterval(intervaloRepeticaoMs);
    acionar(m_direcaoSegurada);
}

void Entrada::atualizarDispositivo()
{
    // O controle tem prioridade: teclado e mouse só aparecem sem nenhum controle.
    const Dispositivo novo = m_controles.isEmpty() ? Teclado : m_controles.value(m_ultimoControle, Generico);
    if (novo == m_dispositivo)
        return;
    m_dispositivo = novo;
    emit dispositivoChanged();
    emit glifosChanged();
}

Entrada::Acao Entrada::acaoDaTecla(int tecla)
{
    switch (tecla) {
    case Qt::Key_Up: return Cima;
    case Qt::Key_Down: return Baixo;
    case Qt::Key_Left: return Esquerda;
    case Qt::Key_Right: return Direita;
    case Qt::Key_Return:
    case Qt::Key_Enter: return Confirmar;
    case Qt::Key_Escape: return Voltar;
    case Qt::Key_F1: return AcaoX;
    case Qt::Key_F2: return AcaoY;
    case Qt::Key_F3: return Mais;
    case Qt::Key_PageUp: return L;
    case Qt::Key_PageDown: return R;
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_Meta: return Home;
    default: return Nenhuma;
    }
}

bool Entrada::eventFilter(QObject *obj, QEvent *evento)
{
    // Só no nível da janela, para cada evento ser tratado uma vez.
    if (!obj->isWindowType())
        return false;

    if (evento->type() == QEvent::KeyPress) {
        // Campo de texto com foco recebe as teclas normalmente.
        if (QObject *foco = QGuiApplication::focusObject()) {
            QInputMethodQueryEvent consulta(Qt::ImEnabled);
            QCoreApplication::sendEvent(foco, &consulta);
            if (consulta.value(Qt::ImEnabled).toBool())
                return false;
        }
        const auto *tecla = static_cast<QKeyEvent *>(evento);
        const Acao acao = acaoDaTecla(tecla->key());
        if (acao == Nenhuma) {
            emit atividade();
            return false;
        }
        acionar(acao);
        return true;
    }

    if (evento->type() == QEvent::MouseMove) {
        const QPointF pos = static_cast<QMouseEvent *>(evento)->globalPosition();
        if (pos != m_posMouse) {
            m_posMouse = pos;
            ++m_movimentosMouse;
            definirCursorVisivel(true);
            m_esconderCursor.start();
            emit atividade();
        }
        return false;
    }

    if (evento->type() == QEvent::MouseButtonPress) {
        // Botão direito do mouse = voltar, em qualquer lugar.
        if (static_cast<QMouseEvent *>(evento)->button() == Qt::RightButton) {
            acionar(Voltar);
            return true;
        }
    }
    return false;
}
