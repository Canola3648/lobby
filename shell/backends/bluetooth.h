// Bluetooth: adapter and devices through BlueZ (headphones, speakers,
// controllers). Registers a simple agent that accepts pairing without a code,
// which is the case for headphones and controllers. Without an adapter,
// "available" stays false.
#pragma once

#include <QObject>
#include <QVariantList>
#include <functional>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QTimer;

class Bluetooth : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY changed)
    Q_PROPERTY(bool isOn READ isOn NOTIFY changed)
    Q_PROPERTY(bool searching READ searching NOTIFY changed)
    // [{ caminho, nome, tipo ("audio", "controle", "outro"), pareado, conectado }]
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit Bluetooth(QObject *parent);
    static Bluetooth *instance();
    static Bluetooth *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return !m_adapter.isEmpty(); }
    bool isOn() const { return m_isOn; }
    bool searching() const { return m_searching; }
    QVariantList devices() const { return m_devices; }
    bool busy() const { return m_busy; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void turnOn(bool isOn);
    Q_INVOKABLE void search();
    Q_INVOKABLE void stopSearching();
    // Pairs (if needed), marks as trusted and connects.
    Q_INVOKABLE void connectTo(const QString &path);
    Q_INVOKABLE void disconnectFrom(const QString &path);
    Q_INVOKABLE void forget(const QString &path);
    // Forgets all paired controllers (Disconnect controllers).
    Q_INVOKABLE int forgetControllers();

    // For the tests: type by the BlueZ icon and class.
    static QString deviceType(const QString &icon, uint kind);

signals:
    void changed();
    void busyChanged();
    void operationDone(bool ok, const QString &message);

private slots:
    void somethingChanged();

private:
    void setBusy(bool o);
    void registerAgent();
    void call(const QString &path, const QString &iface, const QString &method, const QString &success,
                std::function<void()> after = {});
    QString m_adapter;
    bool m_isOn = false;
    bool m_searching = false;
    bool m_busy = false;
    QVariantList m_devices;
    QTimer *m_delay;
    QTimer *m_searchEnd;
};
