// Armazenamento: espaço dos discos (Gerenciar dados) e quanto ocupam as
// pastas padrão de capturas, vídeos e downloads.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Storage : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ nome, livre ("25,6 GB"), ocupado (0..1) }]: disco do sistema e,
    // se houver, a pasta pessoal em outro disco ou um disco externo.
    Q_PROPERTY(QVariantList disks READ disks NOTIFY disksChanged)
    // [{ nome, caminho, tamanho ("1,2 GB") }] de Imagens, Vídeos e Downloads.
    Q_PROPERTY(QVariantList folders READ folders NOTIFY foldersChanged)

public:
    explicit Storage(QObject *parent);
    static Storage *instance();
    static Storage *create(QQmlEngine *, QJSEngine *);

    QVariantList disks() const { return m_disks; }
    QVariantList folders() const { return m_folders; }

    Q_INVOKABLE void refresh();
    static QString formatSize(qint64 bytes);

signals:
    void disksChanged();
    void foldersChanged();

private:
    QVariantList m_disks;
    QVariantList m_folders;
};
