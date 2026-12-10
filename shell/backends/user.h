// Usuario: quem está usando o Lobby (apelido, ícone, se é administrador)
// e se o primeiro boot já foi feito. Guardado em ~/.config/Lobby/lblaunch.ini.
#pragma once

#include <QColor>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QSettings;

class User : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString login READ login CONSTANT)
    // Nome que veio do Linux (GECOS ou login); sugestão de apelido no primeiro boot.
    Q_PROPERTY(QString systemName READ systemName CONSTANT)
    Q_PROPERTY(QString nickname READ nickname WRITE setNickname NOTIFY profileChanged)
    Q_PROPERTY(bool admin READ admin NOTIFY adminChanged)
    // Ícone: cor de fundo e desenho (letra, escudo, estrela, raio, coracao, controle).
    Q_PROPERTY(QColor iconColor READ iconColor WRITE setIconColor NOTIFY profileChanged)
    Q_PROPERTY(QString iconDrawing READ iconDrawing WRITE setIconDrawing NOTIFY profileChanged)
    // ID do usuário (LB-0000-0000-0000): sorteado na primeira vez e, com o
    // Serviço online, derivado da chave do cofre (Social::idCurto).
    Q_PROPERTY(QString userId READ userId NOTIFY profileChanged)
    Q_PROPERTY(bool firstBootDone READ firstBootDone WRITE setFirstBootDone NOTIFY firstBootDoneChanged)

public:
    explicit User(QObject *parent);
    ~User() override;
    static User *instance();
    static User *create(QQmlEngine *, QJSEngine *);

    QString login() const { return m_login; }
    QString systemName() const { return m_systemName; }
    QString nickname() const;
    void setNickname(const QString &nickname);
    bool admin() const { return m_admin; }
    QColor iconColor() const;
    void setIconColor(const QColor &colorValue);
    QString iconDrawing() const;
    void setIconDrawing(const QString &drawing);
    bool firstBootDone() const;
    void setFirstBootDone(bool done);

    QString userId() const;
    // Troca o ID do usuário por um novo (sem o Serviço online).
    Q_INVOKABLE void issueNewId();
    // Com o Serviço online, o ID vem da chave do cofre do TermChat.
    void setKeyId(const QString &id);
    static QString generateId();

    // Lê de novo os grupos (depois de virar administrador).
    Q_INVOKABLE void updateAdmin();

signals:
    void profileChanged();
    void adminChanged();
    void firstBootDoneChanged();

private:
    QString m_login;
    QString m_systemName;
    bool m_admin = false;
    QSettings *m_config;
};
