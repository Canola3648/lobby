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

    m_segurarCaptura.setSingleShot(true);
    m_segurarCaptura.setInterval(tempoSegurarHomeMs);
    connect(&m_segurarCaptura, &QTimer::timeout, this, [this] {
        m_capturaUsada = true;
        acionar(CapturaSegurada);
    });
    m_segurarHome.setSingleShot(true);
    m_segurarHome.setInterval(tempoSegurarHomeMs);
    connect(&m_segurarHome, &QTimer::timeout, this, [this] {
        if (m_homeApertado) {
            m_homeUsado = true;
            acionar(HomeSegurado);
        }
    });

    m_esconderCursor.setSingleShot(true);
    m_esconderCursor.setInterval(5000);
    connect(&m_esconderCursor, &QTimer::timeout, this, [this] { definirCursorVisivel(false); });
}

void Entrada::definirCursorVisivel(bool visivel)
{
    if (visivel != m_cursorVisivel) {
        m_cursorVisivel = visivel;
        emit cursorVisivelChanged();
    }
    aplicarCursor();
}

void Entrada::aplicarCursor()
{
    const bool emBranco = m_modoJogo || !m_cursorVisivel;
    if (emBranco == m_cursorEmBranco)
        return;
    m_cursorEmBranco = emBranco;
    // O cursor em branco vale para todas as janelas do shell (no eglfs, esconde o do KMS).
    if (emBranco)
        QGuiApplication::setOverrideCursor(QCursor(Qt::BlankCursor));
    else
        QGuiApplication::restoreOverrideCursor();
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
    case BotaoCaptura: return Captura;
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
    return nomeFamilia(m_dispositivo);
}

QString Entrada::nomeFamilia(Dispositivo familia)
{
    switch (familia) {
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

void Entrada::conectarControle(int id, Dispositivo familia, const QString &nome)
{
    if (familia == Teclado)
        familia = Generico;
    m_controles.insert(id, familia);
    m_nomes.insert(id, nome);
    if (!m_ordem.contains(id))
        m_ordem.append(id);
    emit ordemMudou();
    // Com vários controles, o rodapé mostra o que deu o último comando.
    // Conectar também conta como comando: quem acabou de pegar o controle quer usá-lo.
    m_ultimoControle = id;
    emit controlesChanged();
    atualizarDispositivo();
}

void Entrada::desconectarControle(int id)
{
    m_menosSegurado.remove(id);
    m_lr.remove(id);
    m_nomes.remove(id);
    m_novaOrdem.removeAll(id);
    if (m_ordem.removeAll(id) > 0)
        emit ordemMudou();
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

void Entrada::homeApertado()
{
    if (m_homeApertado)
        return;
    m_homeApertado = true;
    m_homeUsado = false;
    m_segurarHome.start();
}

void Entrada::homeSolto()
{
    if (!m_homeApertado)
        return;
    m_homeApertado = false;
    m_segurarHome.stop();
    if (!m_homeUsado)
        acionar(Home);
}

void Entrada::capturaApertada()
{
    if (m_capturaApertada)
        return;
    m_capturaApertada = true;
    m_capturaUsada = false;
    m_segurarCaptura.start();
}

void Entrada::capturaSolta()
{
    if (!m_capturaApertada)
        return;
    m_capturaApertada = false;
    m_capturaPorCombo = -1;
    m_segurarCaptura.stop();
    if (!m_capturaUsada)
        acionar(Captura);
}

void Entrada::setModoJogo(bool modo)
{
    if (modo == m_modoJogo)
        return;
    m_modoJogo = modo;
    m_repeticao.stop();
    m_direcaoSegurada = Nenhuma;
    // No jogo, o cursor é o que o jogo pede (desenhado pelo compositor dos
    // jogos) e também some depois de 5 s parado.
    m_esconderCursor.start();
    aplicarCursor();
    emit modoJogoChanged();
}

void Entrada::botaoControle(int id, Botao botao, bool pressionado)
{
    if (!m_controles.contains(id))
        return;
    if (botao == BotaoHome) {
        if (m_ultimoControle != id && pressionado) {
            m_ultimoControle = id;
            atualizarDispositivo();
        }
        pressionado ? homeApertado() : homeSolto();
        return;
    }
    // Captura: vale em qualquer tela, também por cima do jogo.
    if (botao == BotaoCaptura) {
        pressionado ? capturaApertada() : capturaSolta();
        return;
    }
    if (botao == BotaoMenos) {
        if (pressionado)
            m_menosSegurado.insert(id);
        else
            m_menosSegurado.remove(id);
    }
    // Mudar ordem: L + R juntos dão o próximo número de jogador.
    if (botao == BotaoL || botao == BotaoR) {
        const int bit = botao == BotaoL ? 1 : 2;
        int &lr = m_lr[id];
        lr = pressionado ? (lr | bit) : (lr & ~bit);
        if (m_definindoOrdem && lr == 3 && !m_novaOrdem.contains(id)) {
            m_novaOrdem.append(id);
            emit controlesChanged();
            emit vibracaoPedida(id, 250);
            return;
        }
    }
    if (botao == BotaoL && pressionado && m_menosSegurado.contains(id)) {
        m_capturaPorCombo = id;
        capturaApertada();
        return;
    }
    if (botao == BotaoL && !pressionado && m_capturaPorCombo == id) {
        capturaSolta();
        return;
    }
    // No jogo, os botões são só do jogo.
    if (m_modoJogo)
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

QVariantList Entrada::controles() const
{
    QVariantList lista;
    // Na ordem dos jogadores; no "Mudar ordem", quem já apertou L + R primeiro.
    QList<int> ids = m_definindoOrdem ? m_novaOrdem : m_ordem;
    for (int id : m_ordem)
        if (!ids.contains(id))
            ids.append(id);
    for (int id : std::as_const(ids)) {
        const QString nome = m_nomes.value(id);
        lista << QVariantMap{
            { QStringLiteral("id"), id },
            { QStringLiteral("familia"), nomeFamilia(m_controles.value(id)) },
            { QStringLiteral("nome"), nome.isEmpty() ? QStringLiteral("Controle") : nome },
            { QStringLiteral("jogador"), jogador(id) },
        };
    }
    return lista;
}

int Entrada::jogador(int id) const
{
    return int((m_definindoOrdem ? m_novaOrdem : m_ordem).indexOf(id)) + 1;
}

void Entrada::iniciarOrdem()
{
    m_definindoOrdem = true;
    m_novaOrdem.clear();
    emit controlesChanged();
}

void Entrada::finalizarOrdem()
{
    if (!m_definindoOrdem)
        return;
    // Quem não apertou L + R vai para o fim, na ordem de antes.
    for (int id : std::as_const(m_ordem))
        if (!m_novaOrdem.contains(id))
            m_novaOrdem.append(id);
    m_ordem = m_novaOrdem;
    m_novaOrdem.clear();
    m_definindoOrdem = false;
    emit controlesChanged();
    emit ordemMudou();
}

void Entrada::vibrar(int id, int ms)
{
    if (id >= 0) {
        emit vibracaoPedida(id, ms);
        return;
    }
    for (int c : std::as_const(m_ordem))
        emit vibracaoPedida(c, ms);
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
    case Qt::Key_Print: return Captura;
    default: return Nenhuma;
    }
}

bool Entrada::eventFilter(QObject *obj, QEvent *evento)
{
    // Só no nível da janela, para cada evento ser tratado uma vez.
    if (!obj->isWindowType())
        return false;

    // Super é o Home do teclado (apertar ou segurar), também durante o jogo.
    if (evento->type() == QEvent::KeyPress || evento->type() == QEvent::KeyRelease) {
        const auto *tecla = static_cast<QKeyEvent *>(evento);
        if (acaoDaTecla(tecla->key()) == Home) {
            if (!tecla->isAutoRepeat())
                evento->type() == QEvent::KeyPress ? homeApertado() : homeSolto();
            return true;
        }
        // Print Screen captura em qualquer tela, também no jogo.
        if (tecla->key() == Qt::Key_Print) {
            if (!tecla->isAutoRepeat())
                evento->type() == QEvent::KeyPress ? capturaApertada() : capturaSolta();
            return true;
        }
    }
    if (m_modoJogo) {
        if (evento->type() == QEvent::KeyPress)
            emit atividade();
        if (evento->type() == QEvent::MouseMove) {
            const QPointF pos = static_cast<QMouseEvent *>(evento)->globalPosition();
            if (pos != m_posMouse) {
                m_posMouse = pos;
                definirCursorVisivel(true);
                m_esconderCursor.start();
                emit atividade();
            }
        }
        return false;
    }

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

    // Toque na tela: vira clique (o Qt sintetiza o mouse), mas sem cursor.
    if (evento->type() == QEvent::TouchBegin || evento->type() == QEvent::TouchUpdate) {
        definirCursorVisivel(false);
        emit atividade();
        return false;
    }

    if (evento->type() == QEvent::MouseMove) {
        const auto *mouse = static_cast<QMouseEvent *>(evento);
        const QPointF pos = mouse->globalPosition();
        const bool doToque = mouse->source() != Qt::MouseEventNotSynthesized
            || (mouse->device() && mouse->device()->type() == QInputDevice::DeviceType::TouchScreen);
        if (pos != m_posMouse) {
            m_posMouse = pos;
            ++m_movimentosMouse;
            if (doToque) {
                emit atividade();
                return false;
            }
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
