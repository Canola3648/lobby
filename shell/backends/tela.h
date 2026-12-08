// Tela: liga e desliga o monitor (DPMS) para o modo repouso.
//
// No eglfs o Qt é o dono (DRM master) do /dev/dri/cardN; usamos o mesmo
// descritor do processo para mudar a propriedade DPMS dos conectores.
// Fora do eglfs (janela, testes) só registra o estado: a tela preta do
// modo repouso fica por conta do QML.
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Tela : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool ligada READ ligada NOTIFY ligadaChanged)

public:
    explicit Tela(QObject *parent);
    static Tela *instancia();
    static Tela *create(QQmlEngine *, QJSEngine *);

    bool ligada() const { return m_ligada; }

    Q_INVOKABLE void desligar();
    Q_INVOKABLE void ligar();

signals:
    void ligadaChanged();

private:
    bool definirDpms(bool ligada);
    bool m_ligada = true;
};
