#include "recording.h"
#include "i18n.h"
#include "captures.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QRegularExpression>
#include <QScreen>
#include <QStandardPaths>

#include <sys/stat.h>

namespace {
const QString vaapiDevice = QStringLiteral("/dev/dri/renderD128");
}

Recording::Recording(QObject *parent)
    : QObject(parent)
{
    m_wfRecorder = QStandardPaths::findExecutable(QStringLiteral("wf-recorder"));
    m_ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    // Only makes sense inside a Wayland compositor with wlr-screencopy (cage).
    m_isAvailable = !m_wfRecorder.isEmpty() && !m_ffmpeg.isEmpty()
        && !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
        && qEnvironmentVariableIntValue("LBLAUNCH_NO_RECORDING") == 0;

    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    m_chunksFolder = (runtime.isEmpty() ? QDir::tempPath() : runtime) + QStringLiteral("/lblaunch-recording");

    if (QFileInfo::exists(vaapiDevice) && qEnvironmentVariableIntValue("LBLAUNCH_RECORDING_NO_VAAPI") == 0)
        m_modes << Mode { true, true } << Mode { true, false };
    m_modes << Mode { false, true } << Mode { false, false };

    // When the shell exits, no orphaned wf-recorder/ffmpeg.
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] { m_isOn = false; stopRecording(); });
    m_restart.setSingleShot(true);
    connect(&m_restart, &QTimer::timeout, this, &Recording::launch);
    // There was already time for the first chunk to come out: it can be saved.
    m_firstChunk.setSingleShot(true);
    m_firstChunk.setInterval((secondsPerChunk + 1) * 1000);
    connect(&m_firstChunk, &QTimer::timeout, this, [this] {
        if (m_capture && m_capture->state() == QProcess::Running)
            setRecording(true);
    });
}

Recording::~Recording()
{
    stopRecording();
}

Recording *Recording::instance()
{
    static Recording *single = new Recording(nullptr);
    return single;
}

Recording *Recording::create(QQmlEngine *, QJSEngine *)
{
    auto *g = instance();
    QJSEngine::setObjectOwnership(g, QJSEngine::CppOwnership);
    return g;
}

QString Recording::folder()
{
    if (const QString p = qEnvironmentVariable("LBLAUNCH_VIDEOS_DIR"); !p.isEmpty())
        return p;
    const QString videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    return videos.isEmpty() ? QDir::homePath() : videos;
}

QString Recording::thumbnail(const QString &video)
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
        + QStringLiteral("/lblaunch/thumbnails/") + QFileInfo(video).fileName() + QStringLiteral(".jpg");
}

void Recording::setIsOn(bool isOn)
{
    isOn = isOn && m_isAvailable;
    if (isOn == m_isOn)
        return;
    m_isOn = isOn;
    emit isOnChanged();
    if (m_isOn) {
        m_mode = 0;
        launch();
    } else {
        m_restart.stop();
        stopRecording();
    }
}

void Recording::setRecording(bool g)
{
    if (g == m_recording)
        return;
    m_recording = g;
    emit recordingChanged();
}

QStringList Recording::captureArguments(const Mode &mode) const
{
    QStringList args {
        QStringLiteral("-y"),
        QStringLiteral("-f"), m_chunksFolder + QStringLiteral("/stream"),
        QStringLiteral("-m"), QStringLiteral("mpegts"),
        // Constant frames, even with a still screen (-D: does not wait for
        // screen changes): a keyframe every 2 s, for the cuts.
        QStringLiteral("-D"),
        QStringLiteral("-r"), QStringLiteral("30"),
        QStringLiteral("-p"), QStringLiteral("g=60"),
    };
    // With a single screen wf-recorder chooses on its own; with several, the
    // shell's.
    if (QGuiApplication::screens().size() > 1 && QGuiApplication::primaryScreen())
        args << QStringLiteral("-o") << QGuiApplication::primaryScreen()->name();
    if (mode.vaapi) {
        args << QStringLiteral("-c") << QStringLiteral("h264_vaapi")
             << QStringLiteral("-d") << vaapiDevice
             << QStringLiteral("-p") << QStringLiteral("b=6M");
    } else {
        // No GPU to encode: 720p and the lightest x264 preset.
        args << QStringLiteral("-c") << QStringLiteral("libx264")
             << QStringLiteral("-x") << QStringLiteral("yuv420p")
             << QStringLiteral("-F") << QStringLiteral("scale=-2:720")
             << QStringLiteral("-p") << QStringLiteral("preset=ultrafast")
             << QStringLiteral("-p") << QStringLiteral("tune=zerolatency")
             << QStringLiteral("-p") << QStringLiteral("crf=26");
    }
    // Sound of what is playing: on PipeWire wf-recorder records the output
    // (stream.capture.sink), not the microphone.
    if (mode.audio)
        args << QStringLiteral("--audio-backend=pipewire") << QStringLiteral("-a") << QStringLiteral("-C") << QStringLiteral("aac");
    return args;
}

void Recording::launch()
{
    if (!m_isOn || m_capture || m_mode >= m_modes.size())
        return;
    QDir(m_chunksFolder).removeRecursively();
    if (!QDir().mkpath(m_chunksFolder)) {
        qWarning("Recording: could not create %s", qPrintable(m_chunksFolder));
        return;
    }
    // FIFO between the two: this way nothing wf-recorder writes to standard
    // output gets mixed into the video.
    const QString stream = m_chunksFolder + QStringLiteral("/stream");
    if (::mkfifo(QFile::encodeName(stream).constData(), 0600) != 0) {
        qWarning("Recording: mkfifo failed");
        return;
    }

    m_cutter = new QProcess(this);
    m_cutter->setProgram(m_ffmpeg);
    m_cutter->setArguments({
        QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"), QStringLiteral("-nostdin"),
        QStringLiteral("-f"), QStringLiteral("mpegts"), QStringLiteral("-i"), stream,
        QStringLiteral("-map"), QStringLiteral("0"), QStringLiteral("-c"), QStringLiteral("copy"),
        QStringLiteral("-f"), QStringLiteral("segment"),
        QStringLiteral("-segment_time"), QString::number(secondsPerChunk),
        QStringLiteral("-segment_wrap"), QString::number(chunksInRing),
        QStringLiteral("-segment_format"), QStringLiteral("mpegts"),
        m_chunksFolder + QStringLiteral("/p%02d.ts"),
    });
    m_cutter->setStandardInputFile(QProcess::nullDevice());
    m_cutter->setStandardOutputFile(QProcess::nullDevice());
    m_cutter->setStandardErrorFile(m_chunksFolder + QStringLiteral("/cutter.log"));

    const Mode mode = m_modes.at(m_mode);
    m_capture = new QProcess(this);
    m_capture->setProgram(m_wfRecorder);
    m_capture->setArguments(captureArguments(mode));
    // No terminal: if it asks something (e.g. which screen), it reads end of file
    // and exits.
    m_capture->setStandardInputFile(QProcess::nullDevice());
    m_capture->setStandardOutputFile(QProcess::nullDevice());
    m_capture->setStandardErrorFile(m_chunksFolder + QStringLiteral("/capture.log"));

    for (QProcess *p : { m_cutter, m_capture }) {
        connect(p, &QProcess::finished, this, &Recording::processExited);
        connect(p, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart)
                processExited();
        });
    }
    m_startPage = QDateTime::currentDateTime();
    m_cutter->start();
    m_capture->start();
    m_firstChunk.start();
    qInfo("Recording: recording (%s%s)", mode.vaapi ? "VAAPI" : "x264", mode.audio ? ", with sound" : ", without sound");
}

void Recording::stopRecording()
{
    m_firstChunk.stop();
    for (QProcess *p : { m_capture, m_cutter }) {
        if (!p)
            continue;
        disconnect(p, nullptr, this, nullptr);
        if (p->state() != QProcess::NotRunning) {
            p->terminate();
            if (!p->waitForFinished(1000)) {
                p->kill();
                p->waitForFinished(1000);
            }
        }
        p->deleteLater();
    }
    m_capture = nullptr;
    m_cutter = nullptr;
    setRecording(false);
    // The chunks stay in memory (XDG_RUNTIME_DIR): leaves nothing behind, but
    // does not delete in the middle of a save.
    if (!m_saving)
        QDir(m_chunksFolder).removeRecursively();
}

void Recording::processExited()
{
    if (!m_capture && !m_cutter)
        return;
    // Exited right after opening: this mode does not work here (no VAAPI, no
    // sound...).
    const bool logo = m_startPage.secsTo(QDateTime::currentDateTime()) < 5;
    QFile log(m_chunksFolder + QStringLiteral("/capture.log"));
    if (log.open(QIODevice::ReadOnly))
        qWarning("Recording: capture stopped: %s", log.readAll().right(400).trimmed().constData());
    stopRecording();
    if (!m_isOn)
        return;
    if (logo)
        ++m_mode;
    if (m_mode >= m_modes.size()) {
        qWarning("Recording: no recording mode worked; holding the capture button will take a screenshot");
        return;
    }
    m_restart.start(logo ? 200 : 2000);
}

QStringList Recording::recentChunks() const
{
    // Each chunk is last modified when it ends: the ones changed in the last 30
    // s have frames inside the window (the current one is included, incomplete).
    const QDateTime limit = QDateTime::currentDateTime().addSecs(-savedSeconds);
    QStringList list;
    const auto chunks = QDir(m_chunksFolder).entryInfoList({ QStringLiteral("p*.ts") }, QDir::Files, QDir::Time);
    for (const QFileInfo &f : chunks) {
        if (f.lastModified() <= limit)
            break;
        if (f.size() > 0)
            list.prepend(f.absoluteFilePath());
    }
    return list;
}

bool Recording::saveClip(const QString &origin)
{
    if (m_saving || !m_recording)
        return false;
    const QStringList chunks = recentChunks();
    if (chunks.isEmpty()) {
        emit failed(trUi("There is no video to save yet."));
        return false;
    }
    const QString dir = folder();
    QDir().mkpath(dir);
    QString name = Captures::buildFileName(origin, QDateTime::currentDateTime());
    name.replace(QRegularExpression(QStringLiteral("\\.png$")), QStringLiteral(".mp4"));
    const QString destination = dir + QLatin1Char('/') + name;
    // Writes to a hidden name and renames at the end: the Gallery never sees a
    // half-written file.
    const QString partial = dir + QStringLiteral("/.") + name + QStringLiteral(".partial");

    m_saving = true;
    emit savingChanged();
    auto *join = new QProcess(this);
    join->setProgram(m_ffmpeg);
    join->setArguments({
        QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"), QStringLiteral("-nostdin"), QStringLiteral("-y"),
        QStringLiteral("-i"), QStringLiteral("concat:") + chunks.join(QLatin1Char('|')),
        QStringLiteral("-map"), QStringLiteral("0"), QStringLiteral("-c"), QStringLiteral("copy"),
        QStringLiteral("-movflags"), QStringLiteral("+faststart"),
        QStringLiteral("-f"), QStringLiteral("mp4"), partial,
    });
    join->setStandardInputFile(QProcess::nullDevice());
    connect(join, &QProcess::finished, this, [this, join, partial, destination](int code, QProcess::ExitStatus status) {
        join->deleteLater();
        if (status != QProcess::NormalExit || code != 0 || !QFile::rename(partial, destination)) {
            qWarning("Recording: ffmpeg failed to join: %s", join->readAllStandardError().trimmed().constData());
            QFile::remove(partial);
            m_saving = false;
            emit savingChanged();
            emit failed(trUi("Could not save the video."));
            return;
        }
        // Thumbnail (last frame) for the notice and the Gallery.
        const QString mini = thumbnail(destination);
        QDir().mkpath(QFileInfo(mini).absolutePath());
        auto *frame = new QProcess(this);
        frame->setStandardInputFile(QProcess::nullDevice());
        connect(frame, &QProcess::finished, this, [this, frame, destination, mini] {
            frame->deleteLater();
            m_saving = false;
            emit savingChanged();
            emit saved(destination, QFileInfo::exists(mini) ? mini : QString());
        });
        frame->start(m_ffmpeg, {
            QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"), QStringLiteral("-nostdin"), QStringLiteral("-y"),
            QStringLiteral("-sseof"), QStringLiteral("-1"), QStringLiteral("-i"), destination,
            QStringLiteral("-frames:v"), QStringLiteral("1"), QStringLiteral("-vf"), QStringLiteral("scale=320:-2"),
            QStringLiteral("-update"), QStringLiteral("1"), mini,
        });
    });
    join->start();
    return true;
}
