// Novidades: canais de notícias. O canal do Lobby vem junto com o sistema
// (assets/novidades/canais.json); os outros são feeds RSS/Atom, baixados
// em segundo plano no máximo uma vez por hora e guardados na pasta de
// cache (XDG). Sem internet, aparece o que já estava guardado.
#pragma once

#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QNetworkAccessManager;
class QSettings;

class News : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ id, nome, publicador, cor, tinta, inicial, seguindo, novo, temFeed }]
    Q_PROPERTY(QVariantList channels READ channels NOTIFY changed)
    // Notícias dos canais seguidos, da mais nova para a mais antiga:
    // [{ canal, nomeCanal, corCanal, tintaCanal, inicial, titulo, texto, link, arte, cor, data, dataTexto }]
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    // Algum canal seguido tem notícia que ainda não foi vista.
    Q_PROPERTY(bool hasNews READ hasNews NOTIFY changed)

public:
    struct Item {
        QString title, caption, link, artwork, colorValue;
        QDateTime data;
    };
    struct Channel {
        QString id, name, publisher, initial, colorValue, tint, feed;
        bool followingDefault = false;
        QList<Item> items;
        QDateTime downloadedAt;
    };

    News(const QString &channelsFile, const QString &cacheFolder, QObject *parent);
    static News *instance();
    static News *create(QQmlEngine *, QJSEngine *);

    QVariantList channels() const;
    QVariantList items() const;
    bool loading() const { return m_pending > 0; }
    bool hasNews() const;

    // Baixa os feeds dos canais seguidos (força = ignora o limite de 1 hora).
    Q_INVOKABLE void refresh(bool force = false);
    Q_INVOKABLE void follow(const QString &id, bool follow);
    // Abriu as Novidades: o que existe agora deixa de ser "Novo".
    Q_INVOKABLE void markSeen();

    // Lê um feed RSS 1.0, RSS 2.0 ou Atom.
    static QList<Item> readFeed(const QByteArray &xml);
    // Tira HTML e espaços sobrando do texto de um feed.
    static QString cleanText(const QString &html);

signals:
    void changed();
    void loadingChanged();

private:
    bool following(const Channel &c) const;
    QDateTime lastDate(const Channel &c) const;
    void download(Channel &c);
    QString cacheFile(const QString &id) const;

    QList<Channel> m_channels;
    QString m_cacheFolder;
    QNetworkAccessManager *m_network = nullptr;
    int m_pending = 0;
    QSettings *m_config;
};
