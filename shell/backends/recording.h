// Recording: always keeps the last seconds of the screen while a software is
// open and, when the capture button is held, saves the last 30 s as video (MP4)
// in the user's Videos folder (XDG).
//
// How it works: wf-recorder captures the cage output (wlr-screencopy) and
// encodes it in H.264 (VAAPI on the GPU when available, otherwise a very light
// x264), sending MPEG-TS through a FIFO to ffmpeg, which cuts it into 2 s
// chunks in a folder in XDG_RUNTIME_DIR (memory) and reuses the names in a ring
// (~40 s). Saving joins the chunks of the last 30 s without re-encoding (-c
// copy). Without wf-recorder or ffmpeg, recording disappears and holding the
// button takes a picture.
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
    // The user turns it on and off (Main: software open and option on).
    Q_PROPERTY(bool isOn READ isOn WRITE setIsOn NOTIFY isOnChanged)
    // Capture is running and there are already chunks to save.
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

    // Saves the last 30 s; "source" goes into the file name, as with pictures.
    Q_INVOKABLE bool saveClip(const QString &origin = QString());

    static QString folder();
    // Video thumbnail in the cache (~/.cache/lblaunch/thumbnails/<name>.jpg).
    static QString thumbnail(const QString &video);

signals:
    void isOnChanged();
    void recordingChanged();
    void savingChanged();
    void saved(const QString &file, const QString &thumbnail);
    void failed(const QString &message);

private:
    // From the best to the simplest: if a mode fails right after opening, try the
    // next one.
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
