// Brilho: luz de fundo da tela interna (notebooks, portáteis) por
// /sys/class/backlight, gravada pelo logind (sem precisar de root).
// Monitores externos não têm luz de fundo controlável: aí o brilho é "por
// software" (o shell escurece a imagem inteira, jogo incluído, com um véu).
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Brilho : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool disponivel READ disponivel CONSTANT)
    Q_PROPERTY(int valor READ valor NOTIFY valorChanged) // 0..100
    // Sem luz de fundo: brilho por software (véu escuro sobre a tela).
    Q_PROPERTY(bool porSoftware READ porSoftware CONSTANT)
    // Opacidade do véu (0 com luz de fundo ou brilho máximo).
    Q_PROPERTY(qreal veu READ veu NOTIFY valorChanged)

public:
    Brilho(const QString &raizSys, QObject *parent);
    static Brilho *instancia();
    static Brilho *create(QQmlEngine *, QJSEngine *);

    bool disponivel() const { return !m_nome.isEmpty(); }
    bool porSoftware() const { return !disponivel(); }
    qreal veu() const;
    // Mínimo do brilho por software (abaixo disso fica escuro demais).
    static constexpr int minimoSoftware = 20;
    int valor() const;
    Q_INVOKABLE void definir(int porcento);
    QString dispositivo() const { return m_nome; }

signals:
    void valorChanged();

private:
    int lerInteiro(const QString &arquivo) const;
    QString m_raiz;
    QString m_nome;
    int m_maximo = 0;
    int m_atual = -1;
};
