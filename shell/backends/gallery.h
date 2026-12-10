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

class Gallery : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ caminho, url, nome, origem, data, video, tamanho }]
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)

public:
    Gallery(const QStringList &folders, QObject *parent);
    static Gallery *instance();
    static Gallery *create(QQmlEngine *, QJSEngine *);

    QVariantList items() const { return m_items; }
    Q_INVOKABLE void refresh();
    // Manda para a lixeira (dá para recuperar pelo gerenciador de arquivos).
    Q_INVOKABLE bool deleteItem(const QStringList &paths);
    // Largura × altura e tamanho, para "Detalhes".
    Q_INVOKABLE QVariantMap details(const QString &path) const;

    static bool isImage(const QString &file);
    Q_INVOKABLE static bool isVideo(const QString &file);
    // "supertux2_2026-12-08_15-46-28-707.png" → "supertux2"; "" se não for do Lobby.
    static QString fileOrigin(const QString &file);

signals:
    void itemsChanged();

private:
    QStringList m_folders;
    QVariantList m_items;
    QFileSystemWatcher m_watcher;
    QTimer m_delay;
};
