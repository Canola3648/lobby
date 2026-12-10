// DisplayPower: turns the monitor on and off (DPMS) for sleep mode.
//
// On eglfs Qt owns (DRM master) /dev/dri/cardN; we use the same process
// descriptor to change the connectors' DPMS property. Outside eglfs (window,
// tests) it only records the state: the black screen of sleep mode is up to
// QML.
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
