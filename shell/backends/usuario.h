// Usuario: quem está usando o Lobby (apelido, ícone, se é administrador)
// e se o primeiro boot já foi feito. Guardado em ~/.config/Lobby/lblaunch.ini.
#pragma once

#include <QColor>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QSettings;

class Usuario : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString login READ login CONSTANT)
    // Nome que veio do Linux (GECOS ou login); sugestão de apelido no primeiro boot.
    Q_PROPERTY(QString nomeDoSistema READ nomeDoSistema CONSTANT)
    Q_PROPERTY(QString apelido READ apelido WRITE setApelido NOTIFY perfilChanged)
    Q_PROPERTY(bool administrador READ administrador NOTIFY administradorChanged)
    // Ícone: cor de fundo e desenho (letra, escudo, estrela, raio, coracao, controle).
    Q_PROPERTY(QColor corIcone READ corIcone WRITE setCorIcone NOTIFY perfilChanged)
    Q_PROPERTY(QString desenhoIcone READ desenhoIcone WRITE setDesenhoIcone NOTIFY perfilChanged)
    // ID do usuário (LB-0000-0000-0000): sorteado na primeira vez e, com o
    // Serviço online, derivado da chave do cofre (Social::idCurto).
    Q_PROPERTY(QString idUsuario READ idUsuario NOTIFY perfilChanged)
    Q_PROPERTY(bool primeiroBootConcluido READ primeiroBootConcluido WRITE setPrimeiroBootConcluido NOTIFY primeiroBootConcluidoChanged)

public:
    explicit Usuario(QObject *parent);
    ~Usuario() override;
    static Usuario *instancia();
    static Usuario *create(QQmlEngine *, QJSEngine *);

    QString login() const { return m_login; }
    QString nomeDoSistema() const { return m_nomeDoSistema; }
    QString apelido() const;
    void setApelido(const QString &apelido);
    bool administrador() const { return m_administrador; }
    QColor corIcone() const;
    void setCorIcone(const QColor &cor);
    QString desenhoIcone() const;
    void setDesenhoIcone(const QString &desenho);
    bool primeiroBootConcluido() const;
    void setPrimeiroBootConcluido(bool concluido);

    QString idUsuario() const;
    // Troca o ID do usuário por um novo (sem o Serviço online).
    Q_INVOKABLE void emitirNovoId();
    // Com o Serviço online, o ID vem da chave do cofre do TermChat.
    void definirIdDaChave(const QString &id);
    static QString gerarId();

    // Lê de novo os grupos (depois de virar administrador).
    Q_INVOKABLE void atualizarAdministrador();

signals:
    void perfilChanged();
    void administradorChanged();
    void primeiroBootConcluidoChanged();

private:
    QString m_login;
    QString m_nomeDoSistema;
    bool m_administrador = false;
    QSettings *m_config;
};
