#include "audio.h"

#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>

namespace {
const QString saidaPadrao = QStringLiteral("@DEFAULT_AUDIO_SINK@");

QByteArray rodar(const QString &programa, const QStringList &args, bool *ok)
{
    QProcess p;
    p.start(programa, args);
    *ok = p.waitForFinished(2000) && p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0;
    return p.readAllStandardOutput();
}
} // namespace

Audio::Audio(QObject *parent)
    : QObject(parent)
{
    atualizar();
}

Audio *Audio::instancia()
{
    static Audio *unico = new Audio(nullptr);
    return unico;
}

Audio *Audio::create(QQmlEngine *, QJSEngine *)
{
    auto *a = instancia();
    QJSEngine::setObjectOwnership(a, QJSEngine::CppOwnership);
    return a;
}

bool Audio::lerVolume(const QString &saida, int *volume, bool *mudo)
{
    // "Volume: 0.40" ou "Volume: 0.40 [MUTED]"
    static const QRegularExpression re(QStringLiteral("Volume:\\s*([0-9.]+)"));
    const auto m = re.match(saida);
    if (!m.hasMatch())
        return false;
    *volume = qBound(0, qRound(m.captured(1).toDouble() * 100), 100);
    *mudo = saida.contains(QLatin1String("[MUTED]"));
    return true;
}

QVariantList Audio::lerSaidas(const QByteArray &json, int *atual)
{
    QVariantList lista;
    *atual = -1;
    QString padrao;
    const QJsonArray objetos = QJsonDocument::fromJson(json).array();
    // Nome da saída padrão: metadado "default.audio.sink" = {"name": "..."}.
    for (const auto &v : objetos) {
        const QJsonObject o = v.toObject();
        if (o.value(QLatin1String("type")).toString() != QLatin1String("PipeWire:Interface:Metadata"))
            continue;
        for (const auto &m : o.value(QLatin1String("metadata")).toArray()) {
            const QJsonObject mo = m.toObject();
            if (mo.value(QLatin1String("key")).toString() == QLatin1String("default.audio.sink"))
                padrao = mo.value(QLatin1String("value")).toObject().value(QLatin1String("name")).toString();
        }
    }
    for (const auto &v : objetos) {
        const QJsonObject o = v.toObject();
        if (o.value(QLatin1String("type")).toString() != QLatin1String("PipeWire:Interface:Node"))
            continue;
        const QJsonObject props = o.value(QLatin1String("info")).toObject().value(QLatin1String("props")).toObject();
        if (props.value(QLatin1String("media.class")).toString() != QLatin1String("Audio/Sink"))
            continue;
        const QString nome = props.value(QLatin1String("node.name")).toString();
        QString descricao = props.value(QLatin1String("node.description")).toString();
        if (descricao.isEmpty())
            descricao = nome;
        if (nome == padrao)
            *atual = lista.size();
        lista.append(QVariantMap{ { QStringLiteral("id"), o.value(QLatin1String("id")).toInt() },
                                  { QStringLiteral("nome"), descricao } });
    }
    if (*atual < 0 && !lista.isEmpty())
        *atual = 0;
    return lista;
}

void Audio::atualizar()
{
    bool ok = false;
    int volume = m_volume;
    bool mudo = m_mudo;
    QVariantList saidas;
    int atual = -1;
    if (!QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty()) {
        const QString v = QString::fromUtf8(rodar(QStringLiteral("wpctl"), { QStringLiteral("get-volume"), saidaPadrao }, &ok));
        ok = ok && lerVolume(v, &volume, &mudo);
        bool okDump = false;
        const QByteArray dump = rodar(QStringLiteral("pw-dump"), {}, &okDump);
        if (okDump)
            saidas = lerSaidas(dump, &atual);
    }
    m_disponivel = ok;
    m_volume = volume;
    m_mudo = mudo;
    m_saidas = saidas;
    m_saidaAtual = atual;
    emit mudou();
}

void Audio::definirVolume(int volume)
{
    volume = qBound(0, volume, 100);
    bool ok = false;
    rodar(QStringLiteral("wpctl"), { QStringLiteral("set-volume"), saidaPadrao, QString::number(volume / 100.0, 'f', 2) }, &ok);
    if (ok) {
        m_volume = volume;
        if (m_mudo && volume > 0)
            rodar(QStringLiteral("wpctl"), { QStringLiteral("set-mute"), saidaPadrao, QStringLiteral("0") }, &ok);
        emit mudou();
    }
    atualizar();
}

void Audio::definirMudo(bool mudo)
{
    bool ok = false;
    rodar(QStringLiteral("wpctl"), { QStringLiteral("set-mute"), saidaPadrao, mudo ? QStringLiteral("1") : QStringLiteral("0") }, &ok);
    atualizar();
}

void Audio::escolherSaida(int indice)
{
    if (indice < 0 || indice >= m_saidas.size())
        return;
    bool ok = false;
    rodar(QStringLiteral("wpctl"), { QStringLiteral("set-default"), QString::number(m_saidas[indice].toMap().value(QStringLiteral("id")).toInt()) }, &ok);
    atualizar();
}
