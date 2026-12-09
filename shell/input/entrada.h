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

class Entrada : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(Dispositivo dispositivo READ dispositivo NOTIFY dispositivoChanged)
    Q_PROPERTY(QString nomeDispositivo READ nomeDispositivo NOTIFY dispositivoChanged)
    Q_PROPERTY(bool controleConectado READ controleConectado NOTIFY controlesChanged)
    Q_PROPERTY(int totalControles READ totalControles NOTIFY controlesChanged)
    Q_PROPERTY(Layout layoutForcado READ layoutForcado WRITE setLayoutForcado NOTIFY layoutForcadoChanged)
    // Glifos das dicas do rodapé, pelas chaves do mockup: A, B, X, Y, +, L, R, LS.
    Q_PROPERTY(QVariantMap glifos READ glifos NOTIFY glifosChanged)
    // O cursor some depois de alguns segundos parado e volta ao mexer o mouse.
    Q_PROPERTY(bool cursorVisivel READ cursorVisivel NOTIFY cursorVisivelChanged)
    // Com um jogo na frente, teclado, mouse e botões vão para o jogo; o shell
    // só escuta o Home (apertar ou segurar).
    Q_PROPERTY(bool modoJogo READ modoJogo WRITE setModoJogo NOTIFY modoJogoChanged)
    // Um cartão de senha (polkit ou Serviço online) está aberto: as telas por
    // baixo não reagem aos botões. Quem liga é o Main.
    Q_PROPERTY(bool cartaoAberto MEMBER m_cartaoAberto NOTIFY cartaoAbertoChanged)
    // Controles conectados, na ordem dos jogadores:
    // [{ id, familia ("xbox", "playstation"...), nome, jogador (1, 2...; 0 = sem número) }].
    Q_PROPERTY(QVariantList controles READ controles NOTIFY controlesChanged)
    // "Mudar ordem": cada controle aperta L + R para pegar o próximo número.
    Q_PROPERTY(bool definindoOrdem READ definindoOrdem NOTIFY controlesChanged)

public:
    enum Acao {
        Nenhuma,
        Cima, Baixo, Esquerda, Direita,
        Confirmar, Voltar,
        AcaoX,   // botão de cima (X no padrão Nintendo)
        AcaoY,   // botão da esquerda (Y no padrão Nintendo)
        Mais, Menos, L, R, Home,
        AnalogicoEsq, // apertar o analógico esquerdo (LS)
        HomeSegurado, // segurar o Home: menu rápido
        Captura,      // botão de captura, View + LB ou Print Screen (apertar e soltar)
        CapturaSegurada // segurar a captura: salva os últimos 30 s em vídeo
    };
    Q_ENUM(Acao)

    enum Dispositivo { Teclado, Generico, Xbox, PlayStation, Nintendo, Portatil };
    Q_ENUM(Dispositivo)

    // Botões do controle pela POSIÇÃO física, não pelo rótulo.
    enum Botao {
        FaceBaixo, FaceDireita, FaceEsquerda, FaceCima,
        DirCima, DirBaixo, DirEsquerda, DirDireita,
        BotaoL, BotaoR, BotaoMais, BotaoMenos, BotaoHome, BotaoLS,
        BotaoCaptura // Share (Xbox Series), Create (PS5), Capture (Nintendo): MISC1 do SDL
    };
    Q_ENUM(Botao)

    // Onde fica o confirmar. Auto: Nintendo à direita, os demais embaixo.
    enum Layout { LayoutAuto, ConfirmaEmBaixo, ConfirmaADireita };
    Q_ENUM(Layout)

    // Sem construtor padrão: assim o QML usa create() e compartilha a instância do C++.
    explicit Entrada(QObject *parent);

    static Entrada *instancia();
    static Entrada *create(QQmlEngine *, QJSEngine *);

    // Regras puras (testáveis sem hardware).
    static Acao acaoDoBotao(Dispositivo familia, Botao botao, Layout layout);
    static QString glifo(Dispositivo dispositivo, Acao acao, Layout layout);

    Dispositivo dispositivo() const { return m_dispositivo; }
    QString nomeDispositivo() const;
    bool controleConectado() const { return !m_controles.isEmpty(); }
    int totalControles() const { return int(m_controles.size()); }
    Layout layoutForcado() const { return m_layout; }
    void setLayoutForcado(Layout layout);
    QVariantMap glifos() const;

    // Chamados pelo backend de controles (SDL) — e pelos testes/simulação.
    Q_INVOKABLE void conectarControle(int id, Entrada::Dispositivo familia, const QString &nome = QString());
    Q_INVOKABLE void desconectarControle(int id);
    Q_INVOKABLE void botaoControle(int id, Entrada::Botao botao, bool pressionado);

    // Dispara uma ação como se viesse de um dispositivo.
    Q_INVOKABLE void acionar(Entrada::Acao acao);

    static Acao acaoDaTecla(int tecla);
    static QString nomeFamilia(Dispositivo familia);

    QVariantList controles() const;
    bool definindoOrdem() const { return m_definindoOrdem; }
    // Número do jogador (1, 2...) ou 0.
    int jogador(int id) const;
    Q_INVOKABLE void iniciarOrdem();
    Q_INVOKABLE void finalizarOrdem();
    // Faz o controle vibrar (id -1 = todos), para achar qual é qual.
    Q_INVOKABLE void vibrar(int id = -1, int ms = 600);

    // Conta movimentos reais do mouse. O "passar por cima" só seleciona
    // quando o mouse mexeu de verdade (e não quando a tela rolou por baixo
    // de um cursor parado).
    quint64 movimentosMouse() const { return m_movimentosMouse; }

    bool cursorVisivel() const { return m_cursorVisivel; }
    bool modoJogo() const { return m_modoJogo; }
    void setModoJogo(bool modo);
    // O Home age ao soltar; segurando por este tempo vira HomeSegurado.
    static constexpr int tempoSegurarHomeMs = 500;
    // Tempo parado até esconder o cursor (padrão 5 s).
    void setTempoEsconderCursor(int ms) { m_esconderCursor.setInterval(ms); }

signals:
    void cartaoAbertoChanged();
    void acionada(Entrada::Acao acao);
    // Qualquer uso (botão, tecla, mouse). Serve para o bloqueio por inatividade.
    void atividade();
    void dispositivoChanged();
    void controlesChanged();
    void layoutForcadoChanged();
    void glifosChanged();
    void cursorVisivelChanged();
    void modoJogoChanged();
    // Para o backend de controles (SDL).
    void vibracaoPedida(int id, int ms);
    void ordemMudou();

protected:
    bool eventFilter(QObject *obj, QEvent *evento) override;

private:
    void atualizarDispositivo();
    void repetirDirecao();

    QHash<int, Dispositivo> m_controles;
    int m_ultimoControle = -1;
    Dispositivo m_dispositivo = Teclado;
    Layout m_layout = LayoutAuto;

    // Repetição ao segurar direcional/analógico do controle.
    QTimer m_repeticao;
    Acao m_direcaoSegurada = Nenhuma;
    int m_controleSegurando = -1;
    quint64 m_movimentosMouse = 0;
    void definirCursorVisivel(bool visivel);
    QTimer m_esconderCursor;
    bool m_cursorVisivel = true;
    // Cursor do sistema em branco: parado há 5 s ou no jogo (lá o compositor
    // desenha o cursor que o próprio jogo pede).
    bool m_cursorEmBranco = false;
    void aplicarCursor();
    QPointF m_posMouse;
    bool m_modoJogo = false;
    bool m_cartaoAberto = false;

    // Home: apertar e soltar = Home; segurar = HomeSegurado.
    void homeApertado();
    void homeSolto();
    QTimer m_segurarHome;
    bool m_homeApertado = false;
    bool m_homeUsado = false;
    // Captura: apertar e soltar = foto; segurar = CapturaSegurada (vídeo).
    void capturaApertada();
    void capturaSolta();
    QTimer m_segurarCaptura;
    bool m_capturaApertada = false;
    bool m_capturaUsada = false;
    int m_capturaPorCombo = -1; // controle que fez View + LB (soltar o LB solta a captura)
    // Controles com View/Select segurado (View + LB = captura, para quem não tem o botão).
    QSet<int> m_menosSegurado;
    // Ordem dos jogadores (ids), nomes dos controles e o "Mudar ordem".
    QList<int> m_ordem;
    QHash<int, QString> m_nomes;
    bool m_definindoOrdem = false;
    QList<int> m_novaOrdem;
    QHash<int, int> m_lr; // bits: 1 = L, 2 = R
};
