// Gravacao: guarda sempre os últimos segundos da tela enquanto um software
// está aberto e, ao segurar o botão de captura, salva os últimos 30 s em
// vídeo (MP4) na pasta Vídeos do usuário (XDG).
//
// Como funciona: o wf-recorder captura a saída do cage (wlr-screencopy) e
// codifica em H.264 (VAAPI na GPU quando há, senão x264 bem leve), mandando
// MPEG-TS por um FIFO para o ffmpeg, que corta em pedaços de 2 s numa pasta
// em XDG_RUNTIME_DIR (memória) e reaproveita os nomes em anel (~40 s). Salvar
// junta os pedaços dos últimos 30 s sem recodificar (-c copy).
// Sem o wf-recorder ou o ffmpeg, a gravação some e segurar o botão tira foto.
#pragma once

#include <QDateTime>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Gravacao : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // wf-recorder e ffmpeg instalados.
    Q_PROPERTY(bool disponivel READ disponivel CONSTANT)
    // Quem usa liga e desliga (o Main: software aberto e opção ligada).
    Q_PROPERTY(bool ligada READ ligada WRITE setLigada NOTIFY ligadaChanged)
    // A captura está rodando e já há pedaços para salvar.
    Q_PROPERTY(bool gravando READ gravando NOTIFY gravandoChanged)
    Q_PROPERTY(bool salvando READ salvando NOTIFY salvandoChanged)

public:
    explicit Gravacao(QObject *parent);
    ~Gravacao() override;
    static Gravacao *instancia();
    static Gravacao *create(QQmlEngine *, QJSEngine *);

    static constexpr int segundosSalvos = 30;
    static constexpr int segundosPorPedaco = 2;
    static constexpr int pedacosNoAnel = 20; // 40 s guardados

    bool disponivel() const { return m_disponivel; }
    bool ligada() const { return m_ligada; }
    void setLigada(bool ligada);
    bool gravando() const { return m_gravando; }
    bool salvando() const { return m_salvando; }

    // Salva os últimos 30 s; "origem" entra no nome do arquivo, como nas fotos.
    Q_INVOKABLE bool salvar(const QString &origem = QString());

    static QString pasta();
    // Miniatura do vídeo no cache (~/.cache/lblaunch/miniaturas/<nome>.jpg).
    static QString miniatura(const QString &video);

signals:
    void ligadaChanged();
    void gravandoChanged();
    void salvandoChanged();
    void salvo(const QString &arquivo, const QString &miniatura);
    void falhou(const QString &mensagem);

private:
    // Do melhor para o mais simples: se um modo falha logo ao abrir, tenta o próximo.
    struct Modo { bool vaapi; bool audio; };
    QList<Modo> m_modos;
    int m_modo = 0;

    void iniciar();
    void parar();
    void processoSaiu();
    QStringList argumentosCaptura(const Modo &modo) const;
    QStringList pedacosRecentes() const;
    void setGravando(bool g);

    bool m_disponivel = false;
    bool m_ligada = false;
    bool m_gravando = false;
    bool m_salvando = false;
    QString m_wfRecorder;
    QString m_ffmpeg;
    QString m_pastaPedacos;
    QProcess *m_captura = nullptr;
    QProcess *m_cortador = nullptr;
    QDateTime m_inicio;
    QTimer m_reinicio;
    QTimer m_primeiroPedaco;
};
