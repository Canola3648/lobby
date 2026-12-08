// Bloqueador de anúncios do navegador, ligado por padrão. Usa as listas
// públicas EasyList (anúncios), EasyList Portuguese e EasyPrivacy
// (rastreadores), baixadas para ~/.cache e atualizadas a cada 4 dias.
// Entende o essencial do formato Adblock Plus:
//   ||dominio^            bloqueia o domínio (e subdomínios)
//   ||dominio^$third-party só quando vem de outro site
//   @@||dominio^          exceção (nunca bloqueia)
//   ##seletor             esconde o elemento em todos os sites
//   site.com##seletor     esconde só naquele site
// O resto (regras por caminho, opções por tipo, sintaxe estendida) fica de
// fora: pega a maior parte dos anúncios sem arriscar quebrar páginas.
#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QWebEngineUrlRequestInterceptor>
#include <memory>

class QNetworkAccessManager;

class Bloqueador : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT
    Q_PROPERTY(bool ativo READ ativo WRITE setAtivo NOTIFY ativoChanged)
    Q_PROPERTY(int regras READ regras NOTIFY regrasChanged)
    // CSS que esconde os anúncios em todos os sites (regras ##).
    Q_PROPERTY(QString cssGeral READ cssGeral NOTIFY regrasChanged)
    // Bloqueados desde que a página atual começou a carregar.
    Q_PROPERTY(int bloqueadosNaPagina READ bloqueadosNaPagina NOTIFY bloqueadosNaPaginaChanged)

public:
    explicit Bloqueador(QObject *parent = nullptr);
    ~Bloqueador() override;

    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

    bool ativo() const { return m_ativo; }
    void setAtivo(bool a);
    int regras() const;
    QString cssGeral() const;
    int bloqueadosNaPagina() const { return m_naPagina; }

    // CSS só daquele site (regras site.com##seletor), para somar ao geral.
    Q_INVOKABLE QString cssDoSite(const QString &host) const;
    Q_INVOKABLE void novaPagina();

    // As regras já compiladas (o parser é público para os testes).
    struct Regras {
        QSet<QString> bloqueio, terceiros, excecoes;
        QStringList seletoresGerais;
        QHash<QString, QStringList> seletoresPorSite;
        QString css;
    };
    static void lerLista(const QString &texto, Regras &r);
    static bool bloquear(const Regras &r, const QString &host, const QString &hostDaPagina);

signals:
    void ativoChanged();
    void regrasChanged();
    void bloqueadosNaPaginaChanged();

private:
    void carregar();
    void baixarSeVencidas();
    QString pasta() const;

    bool m_ativo = true;
    int m_naPagina = 0;
    std::shared_ptr<const Regras> m_regras;
    QNetworkAccessManager *m_rede = nullptr;
    int m_baixando = 0;
    bool m_verificou = false;
    bool m_baixouAlguma = false;
};
