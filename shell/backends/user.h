// User: who is using Lobby (nickname, icon, whether they are an administrator)
// and whether the first boot is done. Kept in ~/.config/Lobby/lblaunch.ini.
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
    // Name that came from Linux (GECOS or login); suggested nickname on the first
    // boot.
    Q_PROPERTY(QString systemName READ systemName CONSTANT)
    Q_PROPERTY(QString nickname READ nickname WRITE setNickname NOTIFY profileChanged)
    Q_PROPERTY(bool admin READ admin NOTIFY adminChanged)
    // Icon: background color and drawing (letter, shield, star, bolt, heart,
    // controller).
    Q_PROPERTY(QColor iconColor READ iconColor WRITE setIconColor NOTIFY profileChanged)
    Q_PROPERTY(QString iconDrawing READ iconDrawing WRITE setIconDrawing NOTIFY profileChanged)
    // User ID (LB-0000-0000-0000): drawn at random the first time and, with the
    // online service, derived from the vault key (Social::shortId).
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
    // Replaces the user ID with a new one (without the online service).
    Q_INVOKABLE void issueNewId();
    // With the online service, the ID comes from the TermChat vault key.
    void setKeyId(const QString &id);
    static QString generateId();

    // Reads the groups again (after becoming an administrator).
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
