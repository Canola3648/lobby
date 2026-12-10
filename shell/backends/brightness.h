// Brightness: backlight of the internal screen (laptops, handhelds) through
// /sys/class/backlight, written by logind (no root needed). External monitors
// have no controllable backlight: then brightness is "by software" (the shell
// darkens the whole image, game included, with a veil).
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
    // No backlight: software brightness (a dark veil over the screen).
    Q_PROPERTY(bool bySoftware READ bySoftware CONSTANT)
    // Veil opacity (0 with a backlight or at full brightness).
    Q_PROPERTY(qreal veil READ veil NOTIFY valueChanged)

public:
    Brightness(const QString &sysRoot, QObject *parent);
    static Brightness *instance();
    static Brightness *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return !m_name.isEmpty(); }
    bool bySoftware() const { return !isAvailable(); }
    qreal veil() const;
    // Minimum software brightness (below that it is too dark).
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
