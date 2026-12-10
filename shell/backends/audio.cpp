#include "audio.h"

#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {
const QString defaultOutput = QStringLiteral("@DEFAULT_AUDIO_SINK@");

QByteArray run(const QString &program, const QStringList &args, bool *ok)
{
    QProcess p;
    p.start(program, args);
    *ok = p.waitForFinished(2000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
    return p.readAllStandardOutput();
}
} // namespace

Audio::Audio(QObject *parent)
    : QObject(parent)
{
    refresh();
}

Audio *Audio::instance()
{
    static Audio *single = new Audio(nullptr);
    return single;
}

Audio *Audio::create(QQmlEngine *, QJSEngine *)
{
    auto *a = instance();
    QJSEngine::setObjectOwnership(a, QJSEngine::CppOwnership);
    return a;
}

bool Audio::readVolume(const QString &output, int *volume, bool *mute)
{
    // "Volume: 0.40" or "Volume: 0.40 [MUTED]"
    static const QRegularExpression re(QStringLiteral("Volume:\\s*([0-9.]+)"));
    const auto m = re.match(output);
    if (!m.hasMatch())
        return false;
    *volume = qBound(0, qRound(m.captured(1).toDouble() * 100), 100);
    *mute = output.contains(QLatin1String("[MUTED]"));
    return true;
}

QVariantList Audio::readOutputs(const QByteArray &json, int *current)
{
    QVariantList list;
    *current = -1;
    QString defaultValue;
    const QJsonArray objects = QJsonDocument::fromJson(json).array();
    // Name of the default output: metadata "default.audio.sink" = {"name":
    // "..."}.
    for (const auto &v : objects) {
        const QJsonObject o = v.toObject();
        if (o.value(QLatin1String("type")).toString() != QLatin1String("PipeWire:Interface:Metadata"))
            continue;
        for (const auto &m : o.value(QLatin1String("metadata")).toArray()) {
            const QJsonObject mo = m.toObject();
            if (mo.value(QLatin1String("key")).toString() == QLatin1String("default.audio.sink"))
                defaultValue = mo.value(QLatin1String("value")).toObject().value(QLatin1String("name")).toString();
        }
    }
    for (const auto &v : objects) {
        const QJsonObject o = v.toObject();
        if (o.value(QLatin1String("type")).toString() != QLatin1String("PipeWire:Interface:Node"))
            continue;
        const QJsonObject props = o.value(QLatin1String("info")).toObject().value(QLatin1String("props")).toObject();
        if (props.value(QLatin1String("media.class")).toString() != QLatin1String("Audio/Sink"))
            continue;
        const QString name = props.value(QLatin1String("node.name")).toString();
        QString description = props.value(QLatin1String("node.description")).toString();
        if (description.isEmpty())
            description = name;
        if (name == defaultValue)
            *current = list.size();
        list.append(QVariantMap{ { QStringLiteral("id"), o.value(QLatin1String("id")).toInt() },
                                  { QStringLiteral("name"), description } });
    }
    if (*current < 0 && !list.isEmpty())
        *current = 0;
    return list;
}

void Audio::refresh()
{
    bool ok = false;
    int volume = m_volume;
    bool mute = m_mute;
    QVariantList outputs;
    int current = -1;
    if (!QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty()) {
        const QString v = QString::fromUtf8(run(QStringLiteral("wpctl"), { QStringLiteral("get-volume"), defaultOutput }, &ok));
        ok = ok && readVolume(v, &volume, &mute);
        bool okDump = false;
        const QByteArray dump = run(QStringLiteral("pw-dump"), {}, &okDump);
        if (okDump)
            outputs = readOutputs(dump, &current);
    }
    m_isAvailable = ok;
    m_volume = volume;
    m_mute = mute;
    m_outputs = outputs;
    m_currentOutput = current;
    emit changed();
}

void Audio::setVolume(int volume)
{
    volume = qBound(0, volume, 100);
    bool ok = false;
    run(QStringLiteral("wpctl"), { QStringLiteral("set-volume"), defaultOutput, QString::number(volume / 100.0, 'f', 2) }, &ok);
    if (ok) {
        m_volume = volume;
        if (m_mute && volume > 0)
            run(QStringLiteral("wpctl"), { QStringLiteral("set-mute"), defaultOutput, QStringLiteral("0") }, &ok);
        emit changed();
    }
    refresh();
}

void Audio::setMute(bool mute)
{
    bool ok = false;
    run(QStringLiteral("wpctl"), { QStringLiteral("set-mute"), defaultOutput, mute ? QStringLiteral("1") : QStringLiteral("0") }, &ok);
    refresh();
}

void Audio::chooseOutput(int idx)
{
    if (idx < 0 || idx >= m_outputs.size())
        return;
    bool ok = false;
    run(QStringLiteral("wpctl"), { QStringLiteral("set-default"), QString::number(m_outputs[idx].toMap().value(QStringLiteral("id")).toInt()) }, &ok);
    refresh();
}
