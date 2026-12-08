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

    Q_PROPERTY(bool disponivel READ disponivel NOTIFY mudou)
    Q_PROPERTY(int volume READ volume NOTIFY mudou)        // 0..100
    Q_PROPERTY(bool mudo READ mudo NOTIFY mudou)
    // [{ id, nome }] das saídas; "saidaAtual" é o índice da padrão.
    Q_PROPERTY(QVariantList saidas READ saidas NOTIFY mudou)
    Q_PROPERTY(int saidaAtual READ saidaAtual NOTIFY mudou)

public:
    explicit Audio(QObject *parent);
    static Audio *instancia();
    static Audio *create(QQmlEngine *, QJSEngine *);

    bool disponivel() const { return m_disponivel; }
    int volume() const { return m_volume; }
    bool mudo() const { return m_mudo; }
    QVariantList saidas() const { return m_saidas; }
    int saidaAtual() const { return m_saidaAtual; }

    Q_INVOKABLE void atualizar();
    Q_INVOKABLE void definirVolume(int volume);
    Q_INVOKABLE void definirMudo(bool mudo);
    Q_INVOKABLE void escolherSaida(int indice);

    // Para os testes.
    static bool lerVolume(const QString &saidaWpctl, int *volume, bool *mudo);
    static QVariantList lerSaidas(const QByteArray &json, int *atual);

signals:
    void mudou();

private:
    bool m_disponivel = false;
    int m_volume = 0;
    bool m_mudo = false;
    QVariantList m_saidas;
    int m_saidaAtual = -1;
};
