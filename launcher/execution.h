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

class Execution : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString activeId READ activeId NOTIFY currentStateChanged)
    Q_PROPERTY(QString activeName READ activeName NOTIFY currentStateChanged)
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY currentStateChanged)
    // Suspenso (SIGSTOP no grupo) enquanto o shell está na frente: o jogo
    // para e não lê o controle em segundo plano (muitos leem o controle
    // direto, como o SDL com eventos em segundo plano e o navegador).
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    // Socket do compositor do shell (o QML informa ao criar o compositor).
    Q_PROPERTY(QString socketWayland READ socketWayland WRITE setSocketWayland NOTIFY socketWaylandChanged)
    // false em testes e sem plataforma gráfica (offscreen): sem compositor.
    Q_PROPERTY(bool compositorAvailable READ compositorAvailable CONSTANT)

public:
    explicit Execution(QObject *parent);
    ~Execution() override;
    static Execution *instance();
    static Execution *create(QQmlEngine *, QJSEngine *);

    QString activeId() const { return m_id; }
    QString activeName() const { return m_name; }
    bool isRunning() const { return !m_id.isEmpty(); }
    bool suspended() const { return m_suspended; }
    void setSuspended(bool s);
    QString socketWayland() const { return m_socket; }
    void setSocketWayland(const QString &s);
    bool compositorAvailable() const;

    // Abre o jogo da Biblioteca. false se já houver um aberto ou não existir.
    Q_INVOKABLE bool launch(const QString &id);
    Q_INVOKABLE void close();
    // Navegador (lblaunch-browser): abre como um jogo, no lugar do que estiver aberto.
    static constexpr const char *browserId = "lblaunch-browser";
    Q_INVOKABLE bool startBrowser(const QString &address = QString());
    // Caminho do lblaunch-browser (ao lado do shell, na árvore de build ou no PATH); "" se não houver.
    Q_INVOKABLE QString browserProgram() const;
    // Para os testes: abre um comando qualquer.
    bool startCommand(const QString &id, const QString &name, const QStringList &command);

    // pid pertence ao jogo (o próprio processo, um filho dele ou o Xwayland)?
    Q_INVOKABLE bool gamePid(qint64 pid) const;
    // pid é o Xwayland do jogo? (a janela dele só aparece se o jogo não
    // tiver uma janela Wayland própria)
    Q_INVOKABLE bool isXwayland(qint64 pid) const { return pid > 0 && m_xwayland && m_xwayland->processId() == pid; }

    // Ambiente do jogo: Wayland primeiro, X11 de reserva.
    static QProcessEnvironment environment(const QProcessEnvironment &base, const QString &socket, const QString &display);

signals:
    void currentStateChanged();
    void suspendedChanged();
    void socketWaylandChanged();
    void ended(const QString &id, int code);
    void failed(const QString &message);

private:
    void processFinished(int code);
    // Display X11 "sob demanda": o shell reserva o número e abre os sockets;
    // o Xwayland só sobe quando um cliente X11 conecta (jogos Wayland nunca
    // pagam por ele). Devolve o número ou -1.
    int prepareXDisplay();
    void startXwayland();
    void openProcess(int display);
    void endXwayland();
    void clearAll();

    QString m_id, m_name, m_socket;
    QStringList m_command;
    QPointer<QProcess> m_process;
    QPointer<QProcess> m_xwayland;
    QList<class QSocketNotifier *> m_xWarnings;
    QList<int> m_fdsX;        // sockets de escuta (abstrato e em /tmp/.X11-unix)
    int m_displayX = -1;
    qint64 m_pgid = 0;
    qint64 m_startPage = 0; // ms desde a época, para o histórico de jogo
    bool m_suspended = false;
    qint64 m_suspendedSince = 0, m_suspendedTime = 0; // fora do tempo de jogo
    void signalGroup(int sig) const;

public:
    // Para os testes.
    int displayX() const { return m_displayX; }
    bool xwaylandRunning() const { return m_xwayland != nullptr; }
};
