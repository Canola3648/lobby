// Favoritos do navegador: lista de { titulo, endereco } num JSON na pasta
// de dados do navegador (~/.local/share/lblaunch/lblaunch-browser), fora
// da pasta do QtWebEngine: limpar os dados de navegação não apaga os favoritos.
#pragma once

#include <QObject>
#include <QVariantList>

class Favoritos : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList lista READ lista NOTIFY listaChanged)

public:
    // arquivo vazio: o padrão (favoritos.json na pasta de dados).
    explicit Favoritos(const QString &arquivo = QString(), QObject *parent = nullptr);

    QVariantList lista() const { return m_lista; }
    Q_INVOKABLE bool contem(const QString &endereco) const;
    // O mais novo fica em primeiro. Repetido: só atualiza o título.
    Q_INVOKABLE void adicionar(const QString &titulo, const QString &endereco);
    Q_INVOKABLE void remover(const QString &endereco);

signals:
    void listaChanged();

private:
    void salvar() const;
    QString m_arquivo;
    QVariantList m_lista;
};

// Dados de navegação: apagar tudo o que os sites guardam (cookies, cache,
// histórico, armazenamento local). Com o navegador aberto o Chromium segura
// esses arquivos; por isso a limpeza marca e o navegador reabre sozinho
// (mesmo processo, via exec), apagando a pasta antes de iniciar o QtWebEngine.
class DadosNavegacao : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString pastaDados READ pastaDados CONSTANT)
    Q_PROPERTY(QString pastaCache READ pastaCache CONSTANT)
public:
    using QObject::QObject;
    static QString pastaDados();
    static QString pastaCache();
    // Chamada no main, antes do QtWebEngine: apaga se foi pedido.
    static void limparSePedido();
    // Marca, salva o endereço atual e reabre o navegador.
    Q_INVOKABLE void limparEReabrir(const QString &enderecoAtual);
};
