// Capturas de tela: foto da janela inteira do shell, já composta (Home,
// menus e o jogo aberto, que é cliente do compositor do shell). Salva em
// PNG na pasta Imagens do usuário (XDG), sem pasta própria.
#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Captures : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)

public:
    explicit Captures(QObject *parent);
    static Captures *instance();
    static Captures *create(QQmlEngine *, QJSEngine *);

    bool saving() const { return m_saving; }
    // Tira a foto agora; o arquivo é gravado em outra thread e chega em salva().
    // "origem" entra no nome (ex.: id do jogo); vazio = "Lobby".
    Q_INVOKABLE bool capture(QQuickWindow *win, const QString &origin = QString());

    // Pasta e nome do arquivo (para os testes).
    static QString folder();
    static QString buildFileName(const QString &origin, const QDateTime &when);
    // Para os testes: outra pasta no lugar de Imagens.
    void setFolder(const QString &folder) { m_folder = folder; }

signals:
    void saved(const QString &file);
    void failed(const QString &message);
    void savingChanged();

private:
    bool m_saving = false;
    QString m_folder;
};
