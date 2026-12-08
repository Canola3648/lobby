#include "gravacao.h"
#include "capturas.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QRegularExpression>
#include <QScreen>
#include <QStandardPaths>

#include <sys/stat.h>

namespace {
const QString dispositivoVaapi = QStringLiteral("/dev/dri/renderD128");
}

Gravacao::Gravacao(QObject *parent)
    : QObject(parent)
{
    m_wfRecorder = QStandardPaths::findExecutable(QStringLiteral("wf-recorder"));
    m_ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    // Só faz sentido dentro de um compositor Wayland com wlr-screencopy (o cage).
    m_disponivel = !m_wfRecorder.isEmpty() && !m_ffmpeg.isEmpty()
        && !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
        && qEnvironmentVariableIntValue("LBLAUNCH_SEM_GRAVACAO") == 0;

    const QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    m_pastaPedacos = (runtime.isEmpty() ? QDir::tempPath() : runtime) + QStringLiteral("/lblaunch-gravacao");

    if (QFileInfo::exists(dispositivoVaapi) && qEnvironmentVariableIntValue("LBLAUNCH_GRAVACAO_SEM_VAAPI") == 0)
        m_modos << Modo { true, true } << Modo { true, false };
    m_modos << Modo { false, true } << Modo { false, false };

    // Ao sair do shell, nada de wf-recorder/ffmpeg órfãos.
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] { m_ligada = false; parar(); });
    m_reinicio.setSingleShot(true);
    connect(&m_reinicio, &QTimer::timeout, this, &Gravacao::iniciar);
    // Já houve tempo de sair o primeiro pedaço: dá para salvar.
    m_primeiroPedaco.setSingleShot(true);
    m_primeiroPedaco.setInterval((segundosPorPedaco + 1) * 1000);
    connect(&m_primeiroPedaco, &QTimer::timeout, this, [this] {
        if (m_captura && m_captura->state() == QProcess::Running)
            setGravando(true);
    });
}

Gravacao::~Gravacao()
{
    parar();
}

Gravacao *Gravacao::instancia()
{
    static Gravacao *unica = new Gravacao(nullptr);
    return unica;
}

Gravacao *Gravacao::create(QQmlEngine *, QJSEngine *)
{
    auto *g = instancia();
    QJSEngine::setObjectOwnership(g, QJSEngine::CppOwnership);
    return g;
}

QString Gravacao::pasta()
{
    if (const QString p = qEnvironmentVariable("LBLAUNCH_PASTA_VIDEOS"); !p.isEmpty())
        return p;
    const QString videos = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    return videos.isEmpty() ? QDir::homePath() : videos;
}

QString Gravacao::miniatura(const QString &video)
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
        + QStringLiteral("/lblaunch/miniaturas/") + QFileInfo(video).fileName() + QStringLiteral(".jpg");
}

void Gravacao::setLigada(bool ligada)
{
    ligada = ligada && m_disponivel;
    if (ligada == m_ligada)
        return;
    m_ligada = ligada;
    emit ligadaChanged();
    if (m_ligada) {
        m_modo = 0;
        iniciar();
    } else {
        m_reinicio.stop();
        parar();
    }
}

void Gravacao::setGravando(bool g)
{
    if (g == m_gravando)
        return;
    m_gravando = g;
    emit gravandoChanged();
}

QStringList Gravacao::argumentosCaptura(const Modo &modo) const
{
    QStringList args {
        QStringLiteral("-y"),
        QStringLiteral("-f"), m_pastaPedacos + QStringLiteral("/fluxo"),
        QStringLiteral("-m"), QStringLiteral("mpegts"),
        // Quadros constantes, mesmo com a tela parada (-D: sem esperar
        // mudança na tela): um quadro-chave a cada 2 s, para os cortes.
        QStringLiteral("-D"),
        QStringLiteral("-r"), QStringLiteral("30"),
        QStringLiteral("-p"), QStringLiteral("g=60"),
    };
    // Com uma tela só o wf-recorder escolhe sozinho; com várias, a do shell.
    if (QGuiApplication::screens().size() > 1 && QGuiApplication::primaryScreen())
        args << QStringLiteral("-o") << QGuiApplication::primaryScreen()->name();
    if (modo.vaapi) {
        args << QStringLiteral("-c") << QStringLiteral("h264_vaapi")
             << QStringLiteral("-d") << dispositivoVaapi
             << QStringLiteral("-p") << QStringLiteral("b=6M");
    } else {
        // Sem GPU para codificar: 720p e o preset mais leve do x264.
        args << QStringLiteral("-c") << QStringLiteral("libx264")
             << QStringLiteral("-x") << QStringLiteral("yuv420p")
             << QStringLiteral("-F") << QStringLiteral("scale=-2:720")
             << QStringLiteral("-p") << QStringLiteral("preset=ultrafast")
             << QStringLiteral("-p") << QStringLiteral("tune=zerolatency")
             << QStringLiteral("-p") << QStringLiteral("crf=26");
    }
    // Som do que está tocando: no PipeWire o wf-recorder grava a saída
    // (stream.capture.sink), não o microfone.
    if (modo.audio)
        args << QStringLiteral("--audio-backend=pipewire") << QStringLiteral("-a") << QStringLiteral("-C") << QStringLiteral("aac");
    return args;
}

void Gravacao::iniciar()
{
    if (!m_ligada || m_captura || m_modo >= m_modos.size())
        return;
    QDir(m_pastaPedacos).removeRecursively();
    if (!QDir().mkpath(m_pastaPedacos)) {
        qWarning("Gravacao: não foi possível criar %s", qPrintable(m_pastaPedacos));
        return;
    }
    // FIFO entre os dois: assim nada que o wf-recorder escreva na saída padrão
    // se mistura ao vídeo.
    const QString fluxo = m_pastaPedacos + QStringLiteral("/fluxo");
    if (::mkfifo(QFile::encodeName(fluxo).constData(), 0600) != 0) {
        qWarning("Gravacao: mkfifo falhou");
        return;
    }

    m_cortador = new QProcess(this);
    m_cortador->setProgram(m_ffmpeg);
    m_cortador->setArguments({
        QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"), QStringLiteral("-nostdin"),
        QStringLiteral("-f"), QStringLiteral("mpegts"), QStringLiteral("-i"), fluxo,
        QStringLiteral("-map"), QStringLiteral("0"), QStringLiteral("-c"), QStringLiteral("copy"),
        QStringLiteral("-f"), QStringLiteral("segment"),
        QStringLiteral("-segment_time"), QString::number(segundosPorPedaco),
        QStringLiteral("-segment_wrap"), QString::number(pedacosNoAnel),
        QStringLiteral("-segment_format"), QStringLiteral("mpegts"),
        m_pastaPedacos + QStringLiteral("/p%02d.ts"),
    });
    m_cortador->setStandardInputFile(QProcess::nullDevice());
    m_cortador->setStandardOutputFile(QProcess::nullDevice());
    m_cortador->setStandardErrorFile(m_pastaPedacos + QStringLiteral("/cortador.log"));

    const Modo modo = m_modos.at(m_modo);
    m_captura = new QProcess(this);
    m_captura->setProgram(m_wfRecorder);
    m_captura->setArguments(argumentosCaptura(modo));
    // Sem terminal: se ele perguntar algo (ex.: qual tela), lê fim de arquivo e sai.
    m_captura->setStandardInputFile(QProcess::nullDevice());
    m_captura->setStandardOutputFile(QProcess::nullDevice());
    m_captura->setStandardErrorFile(m_pastaPedacos + QStringLiteral("/captura.log"));

    for (QProcess *p : { m_cortador, m_captura }) {
        connect(p, &QProcess::finished, this, &Gravacao::processoSaiu);
        connect(p, &QProcess::errorOccurred, this, [this](QProcess::ProcessError erro) {
            if (erro == QProcess::FailedToStart)
                processoSaiu();
        });
    }
    m_inicio = QDateTime::currentDateTime();
    m_cortador->start();
    m_captura->start();
    m_primeiroPedaco.start();
    qInfo("Gravacao: gravando (%s%s)", modo.vaapi ? "VAAPI" : "x264", modo.audio ? ", com som" : ", sem som");
}

void Gravacao::parar()
{
    m_primeiroPedaco.stop();
    for (QProcess *p : { m_captura, m_cortador }) {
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
    m_captura = nullptr;
    m_cortador = nullptr;
    setGravando(false);
    // Os pedaços ficam na memória (XDG_RUNTIME_DIR): não deixa nada para trás,
    // mas não apaga no meio de um salvamento.
    if (!m_salvando)
        QDir(m_pastaPedacos).removeRecursively();
}

void Gravacao::processoSaiu()
{
    if (!m_captura && !m_cortador)
        return;
    // Saiu logo ao abrir: este modo não funciona aqui (sem VAAPI, sem som...).
    const bool logo = m_inicio.secsTo(QDateTime::currentDateTime()) < 5;
    QFile log(m_pastaPedacos + QStringLiteral("/captura.log"));
    if (log.open(QIODevice::ReadOnly))
        qWarning("Gravacao: a captura parou: %s", log.readAll().right(400).trimmed().constData());
    parar();
    if (!m_ligada)
        return;
    if (logo)
        ++m_modo;
    if (m_modo >= m_modos.size()) {
        qWarning("Gravacao: nenhum modo de gravação funcionou; segurar a captura vai tirar foto");
        return;
    }
    m_reinicio.start(logo ? 200 : 2000);
}

QStringList Gravacao::pedacosRecentes() const
{
    // Cada pedaço é modificado pela última vez quando termina: os que mudaram
    // nos últimos 30 s têm imagens dentro da janela (o atual entra, incompleto).
    const QDateTime limite = QDateTime::currentDateTime().addSecs(-segundosSalvos);
    QStringList lista;
    const auto pedacos = QDir(m_pastaPedacos).entryInfoList({ QStringLiteral("p*.ts") }, QDir::Files, QDir::Time);
    for (const QFileInfo &f : pedacos) {
        if (f.lastModified() <= limite)
            break;
        if (f.size() > 0)
            lista.prepend(f.absoluteFilePath());
    }
    return lista;
}

bool Gravacao::salvar(const QString &origem)
{
    if (m_salvando || !m_gravando)
        return false;
    const QStringList pedacos = pedacosRecentes();
    if (pedacos.isEmpty()) {
        emit falhou(QStringLiteral("Ainda não há vídeo para salvar."));
        return false;
    }
    const QString dir = pasta();
    QDir().mkpath(dir);
    QString nome = Capturas::nomeDoArquivo(origem, QDateTime::currentDateTime());
    nome.replace(QRegularExpression(QStringLiteral("\\.png$")), QStringLiteral(".mp4"));
    const QString destino = dir + QLatin1Char('/') + nome;
    // Grava num nome oculto e renomeia no fim: a Galeria não vê o arquivo pela metade.
    const QString parcial = dir + QStringLiteral("/.") + nome + QStringLiteral(".parcial");

    m_salvando = true;
    emit salvandoChanged();
    auto *juntar = new QProcess(this);
    juntar->setProgram(m_ffmpeg);
    juntar->setArguments({
        QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"), QStringLiteral("-nostdin"), QStringLiteral("-y"),
        QStringLiteral("-i"), QStringLiteral("concat:") + pedacos.join(QLatin1Char('|')),
        QStringLiteral("-map"), QStringLiteral("0"), QStringLiteral("-c"), QStringLiteral("copy"),
        QStringLiteral("-movflags"), QStringLiteral("+faststart"),
        QStringLiteral("-f"), QStringLiteral("mp4"), parcial,
    });
    juntar->setStandardInputFile(QProcess::nullDevice());
    connect(juntar, &QProcess::finished, this, [this, juntar, parcial, destino](int codigo, QProcess::ExitStatus status) {
        juntar->deleteLater();
        if (status != QProcess::NormalExit || codigo != 0 || !QFile::rename(parcial, destino)) {
            qWarning("Gravacao: ffmpeg falhou ao juntar: %s", juntar->readAllStandardError().trimmed().constData());
            QFile::remove(parcial);
            m_salvando = false;
            emit salvandoChanged();
            emit falhou(QStringLiteral("Não foi possível salvar o vídeo."));
            return;
        }
        // Miniatura (último quadro) para o aviso e a Galeria.
        const QString mini = miniatura(destino);
        QDir().mkpath(QFileInfo(mini).absolutePath());
        auto *quadro = new QProcess(this);
        quadro->setStandardInputFile(QProcess::nullDevice());
        connect(quadro, &QProcess::finished, this, [this, quadro, destino, mini] {
            quadro->deleteLater();
            m_salvando = false;
            emit salvandoChanged();
            emit salvo(destino, QFileInfo::exists(mini) ? mini : QString());
        });
        quadro->start(m_ffmpeg, {
            QStringLiteral("-hide_banner"), QStringLiteral("-loglevel"), QStringLiteral("error"), QStringLiteral("-nostdin"), QStringLiteral("-y"),
            QStringLiteral("-sseof"), QStringLiteral("-1"), QStringLiteral("-i"), destino,
            QStringLiteral("-frames:v"), QStringLiteral("1"), QStringLiteral("-vf"), QStringLiteral("scale=320:-2"),
            QStringLiteral("-update"), QStringLiteral("1"), mini,
        });
    });
    juntar->start();
    return true;
}
