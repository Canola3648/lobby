// Execucao: o jogo ou app aberto (um por vez, como no console). Abre o
// processo como cliente Wayland do compositor do shell e, para jogos que
// só falam X11, um Xwayland próprio em tela cheia. Fechar encerra o grupo
// de processos inteiro (SIGTERM e, se não sair, SIGKILL).
#pragma once

#include <QObject>
#include <QProcess>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Execucao : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString idAtivo READ idAtivo NOTIFY estadoChanged)
    Q_PROPERTY(QString nomeAtivo READ nomeAtivo NOTIFY estadoChanged)
    Q_PROPERTY(bool rodando READ rodando NOTIFY estadoChanged)
    // Suspenso (SIGSTOP no grupo) enquanto o shell está na frente: o jogo
    // para e não lê o controle em segundo plano (muitos leem o controle
    // direto, como o SDL com eventos em segundo plano e o navegador).
    Q_PROPERTY(bool suspenso READ suspenso WRITE setSuspenso NOTIFY suspensoChanged)
    // Socket do compositor do shell (o QML informa ao criar o compositor).
    Q_PROPERTY(QString socketWayland READ socketWayland WRITE setSocketWayland NOTIFY socketWaylandChanged)
    // false em testes e sem plataforma gráfica (offscreen): sem compositor.
    Q_PROPERTY(bool compositorDisponivel READ compositorDisponivel CONSTANT)

public:
    explicit Execucao(QObject *parent);
    ~Execucao() override;
    static Execucao *instancia();
    static Execucao *create(QQmlEngine *, QJSEngine *);

    QString idAtivo() const { return m_id; }
    QString nomeAtivo() const { return m_nome; }
    bool rodando() const { return !m_id.isEmpty(); }
    bool suspenso() const { return m_suspenso; }
    void setSuspenso(bool s);
    QString socketWayland() const { return m_socket; }
    void setSocketWayland(const QString &s);
    bool compositorDisponivel() const;

    // Abre o jogo da Biblioteca. false se já houver um aberto ou não existir.
    Q_INVOKABLE bool iniciar(const QString &id);
    Q_INVOKABLE void fechar();
    // Navegador (lblaunch-browser): abre como um jogo, no lugar do que estiver aberto.
    static constexpr const char *idNavegador = "lblaunch-browser";
    Q_INVOKABLE bool iniciarNavegador(const QString &endereco = QString());
    // Caminho do lblaunch-browser (ao lado do shell, na árvore de build ou no PATH); "" se não houver.
    Q_INVOKABLE QString programaNavegador() const;
    // Para os testes: abre um comando qualquer.
    bool iniciarComando(const QString &id, const QString &nome, const QStringList &comando);

    // pid pertence ao jogo (o próprio processo, um filho dele ou o Xwayland)?
    Q_INVOKABLE bool pidDoJogo(qint64 pid) const;
    // pid é o Xwayland do jogo? (a janela dele só aparece se o jogo não
    // tiver uma janela Wayland própria)
    Q_INVOKABLE bool ehXwayland(qint64 pid) const { return pid > 0 && m_xwayland && m_xwayland->processId() == pid; }

    // Ambiente do jogo: Wayland primeiro, X11 de reserva.
    static QProcessEnvironment ambiente(const QProcessEnvironment &base, const QString &socket, const QString &display);

signals:
    void estadoChanged();
    void suspensoChanged();
    void socketWaylandChanged();
    void terminou(const QString &id, int codigo);
    void falhou(const QString &mensagem);

private:
    void processoTerminou(int codigo);
    // Display X11 "sob demanda": o shell reserva o número e abre os sockets;
    // o Xwayland só sobe quando um cliente X11 conecta (jogos Wayland nunca
    // pagam por ele). Devolve o número ou -1.
    int prepararDisplayX();
    void iniciarXwayland();
    void abrirProcesso(int display);
    void encerrarXwayland();
    void limpar();

    QString m_id, m_nome, m_socket;
    QStringList m_comando;
    QPointer<QProcess> m_processo;
    QPointer<QProcess> m_xwayland;
    QList<class QSocketNotifier *> m_avisosX;
    QList<int> m_fdsX;        // sockets de escuta (abstrato e em /tmp/.X11-unix)
    int m_displayX = -1;
    qint64 m_pgid = 0;
    qint64 m_inicio = 0; // ms desde a época, para o histórico de jogo
    bool m_suspenso = false;
    qint64 m_suspensoDesde = 0, m_tempoSuspenso = 0; // fora do tempo de jogo
    void sinalGrupo(int sinal) const;

public:
    // Para os testes.
    int displayX() const { return m_displayX; }
    bool xwaylandRodando() const { return m_xwayland != nullptr; }
};
