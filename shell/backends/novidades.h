// Novidades: canais de notícias. O canal do Aspis vem junto com o sistema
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

class Novidades : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ id, nome, publicador, cor, tinta, inicial, seguindo, novo, temFeed }]
    Q_PROPERTY(QVariantList canais READ canais NOTIFY mudou)
    // Notícias dos canais seguidos, da mais nova para a mais antiga:
    // [{ canal, nomeCanal, corCanal, tintaCanal, inicial, titulo, texto, link, arte, cor, data, dataTexto }]
    Q_PROPERTY(QVariantList itens READ itens NOTIFY mudou)
    Q_PROPERTY(bool carregando READ carregando NOTIFY carregandoChanged)
    // Algum canal seguido tem notícia que ainda não foi vista.
    Q_PROPERTY(bool temNovidade READ temNovidade NOTIFY mudou)

public:
    struct Item {
        QString titulo, texto, link, arte, cor;
        QDateTime data;
    };
    struct Canal {
        QString id, nome, publicador, inicial, cor, tinta, feed;
        bool seguindoPadrao = false;
        QList<Item> itens;
        QDateTime baixadoEm;
    };

    Novidades(const QString &arquivoCanais, const QString &pastaCache, QObject *parent);
    static Novidades *instancia();
    static Novidades *create(QQmlEngine *, QJSEngine *);

    QVariantList canais() const;
    QVariantList itens() const;
    bool carregando() const { return m_pendentes > 0; }
    bool temNovidade() const;

    // Baixa os feeds dos canais seguidos (força = ignora o limite de 1 hora).
    Q_INVOKABLE void atualizar(bool forcar = false);
    Q_INVOKABLE void seguir(const QString &id, bool seguir);
    // Abriu as Novidades: o que existe agora deixa de ser "Novo".
    Q_INVOKABLE void marcarVisto();

    // Lê um feed RSS 1.0, RSS 2.0 ou Atom.
    static QList<Item> lerFeed(const QByteArray &xml);
    // Tira HTML e espaços sobrando do texto de um feed.
    static QString textoLimpo(const QString &html);

signals:
    void mudou();
    void carregandoChanged();

private:
    bool seguindo(const Canal &c) const;
    QDateTime ultimaData(const Canal &c) const;
    void baixar(Canal &c);
    QString arquivoCache(const QString &id) const;

    QList<Canal> m_canais;
    QString m_pastaCache;
    QNetworkAccessManager *m_rede = nullptr;
    int m_pendentes = 0;
    QSettings *m_config;
};
