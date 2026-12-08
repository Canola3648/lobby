// Brilho: luz de fundo da tela interna (notebooks, portáteis) por
// /sys/class/backlight, gravada pelo logind (sem precisar de root).
// Monitores externos não aparecem aqui: "disponivel" fica false.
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

public:
    Brilho(const QString &raizSys, QObject *parent);
    static Brilho *instancia();
    static Brilho *create(QQmlEngine *, QJSEngine *);

    bool disponivel() const { return !m_nome.isEmpty(); }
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
