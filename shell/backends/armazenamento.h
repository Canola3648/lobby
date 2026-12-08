// Armazenamento: espaço dos discos (Gerenciar dados) e quanto ocupam as
// pastas padrão de capturas, vídeos e downloads.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Armazenamento : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ nome, livre ("25,6 GB"), ocupado (0..1) }]: disco do sistema e,
    // se houver, a pasta pessoal em outro disco ou um disco externo.
    Q_PROPERTY(QVariantList discos READ discos NOTIFY discosChanged)
    // [{ nome, caminho, tamanho ("1,2 GB") }] de Imagens, Vídeos e Downloads.
    Q_PROPERTY(QVariantList pastas READ pastas NOTIFY pastasChanged)

public:
    explicit Armazenamento(QObject *parent);
    static Armazenamento *instancia();
    static Armazenamento *create(QQmlEngine *, QJSEngine *);

    QVariantList discos() const { return m_discos; }
    QVariantList pastas() const { return m_pastas; }

    Q_INVOKABLE void atualizar();
    static QString formatarTamanho(qint64 bytes);

signals:
    void discosChanged();
    void pastasChanged();

private:
    QVariantList m_discos;
    QVariantList m_pastas;
};
