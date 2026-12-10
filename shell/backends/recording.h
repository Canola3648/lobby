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

class Recording : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // wf-recorder e ffmpeg instalados.
    Q_PROPERTY(bool isAvailable READ isAvailable CONSTANT)
    // Quem usa liga e desliga (o Main: software aberto e opção ligada).
    Q_PROPERTY(bool isOn READ isOn WRITE setIsOn NOTIFY isOnChanged)
    // A captura está rodando e já há pedaços para salvar.
    Q_PROPERTY(bool recording READ recording NOTIFY recordingChanged)
    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)

public:
    explicit Recording(QObject *parent);
    ~Recording() override;
    static Recording *instance();
    static Recording *create(QQmlEngine *, QJSEngine *);

    static constexpr int savedSeconds = 30;
    static constexpr int secondsPerChunk = 2;
    static constexpr int chunksInRing = 20; // 40 s guardados

    bool isAvailable() const { return m_isAvailable; }
    bool isOn() const { return m_isOn; }
    void setIsOn(bool isOn);
    bool recording() const { return m_recording; }
    bool saving() const { return m_saving; }

    // Salva os últimos 30 s; "origem" entra no nome do arquivo, como nas fotos.
    Q_INVOKABLE bool saveClip(const QString &origin = QString());

    static QString folder();
    // Miniatura do vídeo no cache (~/.cache/lblaunch/miniaturas/<nome>.jpg).
    static QString thumbnail(const QString &video);

signals:
    void isOnChanged();
    void recordingChanged();
    void savingChanged();
    void saved(const QString &file, const QString &thumbnail);
    void failed(const QString &message);

private:
    // Do melhor para o mais simples: se um modo falha logo ao abrir, tenta o próximo.
    struct Mode { bool vaapi; bool audio; };
    QList<Mode> m_modes;
    int m_mode = 0;

    void launch();
    void stopRecording();
    void processExited();
    QStringList captureArguments(const Mode &mode) const;
    QStringList recentChunks() const;
    void setRecording(bool g);

    bool m_isAvailable = false;
    bool m_isOn = false;
    bool m_recording = false;
    bool m_saving = false;
    QString m_wfRecorder;
    QString m_ffmpeg;
    QString m_chunksFolder;
    QProcess *m_capture = nullptr;
    QProcess *m_cutter = nullptr;
    QDateTime m_startPage;
    QTimer m_restart;
    QTimer m_firstChunk;
};
