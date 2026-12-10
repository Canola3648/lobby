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

class DisplayPower : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isOn READ isOn NOTIFY isOnChanged)

public:
    explicit DisplayPower(QObject *parent);
    static DisplayPower *instance();
    static DisplayPower *create(QQmlEngine *, QJSEngine *);

    bool isOn() const { return m_isOn; }

    Q_INVOKABLE void powerOff();
    Q_INVOKABLE void turnOn();

signals:
    void isOnChanged();

private:
    bool setDpms(bool isOn);
    bool m_isOn = true;
};
