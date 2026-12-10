// Favoritos do navegador: lista de { titulo, endereco } num JSON na pasta
// de dados do navegador (~/.local/share/lblaunch/lblaunch-browser), fora
// da pasta do QtWebEngine: limpar os dados de navegação não apaga os favoritos.
#pragma once

#include <QObject>
#include <QVariantList>

class Favorites : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY listChanged)

public:
    // arquivo vazio: o padrão (favoritos.json na pasta de dados).
    explicit Favorites(const QString &file = QString(), QObject *parent = nullptr);

    QVariantList list() const { return m_list; }
    Q_INVOKABLE bool has(const QString &address) const;
    // O mais novo fica em primeiro. Repetido: só atualiza o título.
    Q_INVOKABLE void addFriend(const QString &title, const QString &address);
    Q_INVOKABLE void unregister(const QString &address);

signals:
    void listChanged();

private:
    void saveClip() const;
    QString m_file;
    QVariantList m_list;
};

// Dados de navegação: apagar tudo o que os sites guardam (cookies, cache,
// histórico, armazenamento local). Com o navegador aberto o Chromium segura
// esses arquivos; por isso a limpeza marca e o navegador reabre sozinho
// (mesmo processo, via exec), apagando a pasta antes de iniciar o QtWebEngine.
class NavigationData : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString dataFolder READ dataFolder CONSTANT)
    Q_PROPERTY(QString cacheFolder READ cacheFolder CONSTANT)
public:
    using QObject::QObject;
    static QString dataFolder();
    static QString cacheFolder();
    // Chamada no main, antes do QtWebEngine: apaga se foi pedido.
    static void clearIfRequested();
    // Marca, salva o endereço atual e reabre o navegador.
    Q_INVOKABLE void clearAndReopen(const QString &currentAddress);
};
