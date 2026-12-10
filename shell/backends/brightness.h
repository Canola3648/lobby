// Brilho: luz de fundo da tela interna (notebooks, portáteis) por
// /sys/class/backlight, gravada pelo logind (sem precisar de root).
// Monitores externos não têm luz de fundo controlável: aí o brilho é "por
// software" (o shell escurece a imagem inteira, jogo incluído, com um véu).
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Brightness : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isAvailable READ isAvailable CONSTANT)
    Q_PROPERTY(int value READ value NOTIFY valueChanged) // 0..100
    // Sem luz de fundo: brilho por software (véu escuro sobre a tela).
    Q_PROPERTY(bool bySoftware READ bySoftware CONSTANT)
    // Opacidade do véu (0 com luz de fundo ou brilho máximo).
    Q_PROPERTY(qreal veil READ veil NOTIFY valueChanged)

public:
    Brightness(const QString &sysRoot, QObject *parent);
    static Brightness *instance();
    static Brightness *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return !m_name.isEmpty(); }
    bool bySoftware() const { return !isAvailable(); }
    qreal veil() const;
    // Mínimo do brilho por software (abaixo disso fica escuro demais).
    static constexpr int softwareMinimum = 20;
    int value() const;
    Q_INVOKABLE void set(int percent);
    QString device() const { return m_name; }

signals:
    void valueChanged();

private:
    int readInt(const QString &file) const;
    QString m_root;
    QString m_name;
    int m_max = 0;
    int m_current = -1;
};
