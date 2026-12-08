// Galeria: capturas de tela e vídeos das pastas XDG Imagens e Vídeos, do
// mais novo para o mais antigo. O nome do jogo sai do nome do arquivo
// ("<id do jogo>_<data>.png", como a Captura grava); outras imagens da
// pasta aparecem como "Lobby".
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Galeria : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ caminho, url, nome, origem, data, video, tamanho }]
    Q_PROPERTY(QVariantList itens READ itens NOTIFY itensChanged)

public:
    Galeria(const QStringList &pastas, QObject *parent);
    static Galeria *instancia();
    static Galeria *create(QQmlEngine *, QJSEngine *);

    QVariantList itens() const { return m_itens; }
    Q_INVOKABLE void atualizar();
    // Manda para a lixeira (dá para recuperar pelo gerenciador de arquivos).
    Q_INVOKABLE bool apagar(const QStringList &caminhos);
    // Largura × altura e tamanho, para "Detalhes".
    Q_INVOKABLE QVariantMap detalhes(const QString &caminho) const;

    static bool ehImagem(const QString &arquivo);
    Q_INVOKABLE static bool ehVideo(const QString &arquivo);
    // "supertux2_2026-12-08_15-46-28-707.png" → "supertux2"; "" se não for do Lobby.
    static QString origemDoArquivo(const QString &arquivo);

signals:
    void itensChanged();

private:
    QStringList m_pastas;
    QVariantList m_itens;
    QFileSystemWatcher m_vigia;
    QTimer m_atraso;
};
