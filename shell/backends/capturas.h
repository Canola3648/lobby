// Capturas de tela: foto da janela inteira do shell, já composta (Home,
// menus e o jogo aberto, que é cliente do compositor do shell). Salva em
// PNG na pasta Imagens do usuário (XDG), sem pasta própria.
#pragma once

#include <QObject>
#include <QQuickWindow>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Capturas : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool salvando READ salvando NOTIFY salvandoChanged)

public:
    explicit Capturas(QObject *parent);
    static Capturas *instancia();
    static Capturas *create(QQmlEngine *, QJSEngine *);

    bool salvando() const { return m_salvando; }
    // Tira a foto agora; o arquivo é gravado em outra thread e chega em salva().
    // "origem" entra no nome (ex.: id do jogo); vazio = "Aspis".
    Q_INVOKABLE bool capturar(QQuickWindow *janela, const QString &origem = QString());

    // Pasta e nome do arquivo (para os testes).
    static QString pasta();
    static QString nomeDoArquivo(const QString &origem, const QDateTime &quando);
    // Para os testes: outra pasta no lugar de Imagens.
    void setPasta(const QString &pasta) { m_pasta = pasta; }

signals:
    void salva(const QString &arquivo);
    void falhou(const QString &mensagem);
    void salvandoChanged();

private:
    bool m_salvando = false;
    QString m_pasta;
};
