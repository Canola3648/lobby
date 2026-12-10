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

class Blocker : public QWebEngineUrlRequestInterceptor
{
    Q_OBJECT
    Q_PROPERTY(bool isActive READ isActive WRITE setActive NOTIFY isActiveChanged)
    Q_PROPERTY(int rules READ rules NOTIFY rulesChanged)
    // CSS que esconde os anúncios em todos os sites (regras ##).
    Q_PROPERTY(QString generalCss READ generalCss NOTIFY rulesChanged)
    // Bloqueados desde que a página atual começou a carregar.
    Q_PROPERTY(int blockedInPage READ blockedInPage NOTIFY blockedInPageChanged)

public:
    explicit Blocker(QObject *parent = nullptr);
    ~Blocker() override;

    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

    bool isActive() const { return m_isActive; }
    void setActive(bool a);
    int rules() const;
    QString generalCss() const;
    int blockedInPage() const { return m_onPage; }

    // CSS só daquele site (regras site.com##seletor), para somar ao geral.
    Q_INVOKABLE QString siteCss(const QString &host) const;
    Q_INVOKABLE void newPage();

    // As regras já compiladas (o parser é público para os testes).
    struct Rules {
        QSet<QString> lock, third_party, exceptions;
        QStringList generalSelectors;
        QHash<QString, QStringList> selectorsPerSite;
        QString css;
    };
    static void readList(const QString &caption, Rules &r);
    static bool block(const Rules &r, const QString &host, const QString &pageHost);

signals:
    void isActiveChanged();
    void rulesChanged();
    void blockedInPageChanged();

private:
    void load();
    void downloadIfExpired();
    QString folder() const;

    bool m_isActive = true;
    int m_onPage = 0;
    std::shared_ptr<const Rules> m_rules;
    QNetworkAccessManager *m_network = nullptr;
    int m_downloading = 0;
    bool m_checked = false;
    bool m_downloadedAny = false;
};
