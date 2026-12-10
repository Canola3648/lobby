// Audio: volume e saída de som pelo PipeWire (wpctl e pw-dump, do pacote
// pipewire/wireplumber). Sem PipeWire, "disponivel" fica false.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Audio : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY changed)
    Q_PROPERTY(int volume READ volume NOTIFY changed)        // 0..100
    Q_PROPERTY(bool mute READ mute NOTIFY changed)
    // [{ id, nome }] das saídas; "saidaAtual" é o índice da padrão.
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(int currentOutput READ currentOutput NOTIFY changed)

public:
    explicit Audio(QObject *parent);
    static Audio *instance();
    static Audio *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return m_isAvailable; }
    int volume() const { return m_volume; }
    bool mute() const { return m_mute; }
    QVariantList outputs() const { return m_outputs; }
    int currentOutput() const { return m_currentOutput; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void setVolume(int volume);
    Q_INVOKABLE void setMute(bool mute);
    Q_INVOKABLE void chooseOutput(int idx);

    // Para os testes.
    static bool readVolume(const QString &wpctlOutput, int *volume, bool *mute);
    static QVariantList readOutputs(const QByteArray &json, int *current);

signals:
    void changed();

private:
    bool m_isAvailable = false;
    int m_volume = 0;
    bool m_mute = false;
    QVariantList m_outputs;
    int m_currentOutput = -1;
};
