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
    QString socketWayland() const { return m_socket; }
    void setSocketWayland(const QString &s);
    bool compositorDisponivel() const;

    // Abre o jogo da Biblioteca. false se já houver um aberto ou não existir.
    Q_INVOKABLE bool iniciar(const QString &id);
    Q_INVOKABLE void fechar();
    // Para os testes: abre um comando qualquer.
    bool iniciarComando(const QString &id, const QString &nome, const QStringList &comando);

    // pid pertence ao jogo (o próprio processo, um filho dele ou o Xwayland)?
    Q_INVOKABLE bool pidDoJogo(qint64 pid) const;

    // Ambiente do jogo: Wayland primeiro, X11 de reserva.
    static QProcessEnvironment ambiente(const QProcessEnvironment &base, const QString &socket, const QString &display);

signals:
    void estadoChanged();
    void socketWaylandChanged();
    void terminou(const QString &id, int codigo);
    void falhou(const QString &mensagem);

private:
    void processoTerminou(int codigo);
    // Sobe o Xwayland sem travar o compositor (ele é cliente do próprio
    // shell) e chama abrirProcesso com o display, ou -1 se não deu.
    bool iniciarXwayland();
    void xwaylandPronto(int display);
    void abrirProcesso(int display);
    void encerrarXwayland();
    void limpar();

    QString m_id, m_nome, m_socket;
    QStringList m_comando;
    QPointer<QProcess> m_processo;
    QPointer<QProcess> m_xwayland;
    class QSocketNotifier *m_avisoDisplay = nullptr;
    QTimer *m_limiteXwayland = nullptr;
    int m_fdDisplay = -1;
    QByteArray m_numeroDisplay;
    qint64 m_pgid = 0;
};
