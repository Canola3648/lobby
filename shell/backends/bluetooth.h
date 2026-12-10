// Bluetooth: adaptador e dispositivos pelo BlueZ (fones, caixas de som,
// controles). Registra um agente simples que aceita o pareamento sem
// código, que é o caso de fones e controles. Sem adaptador, "disponivel"
// fica false.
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
    // Pareia (se preciso), marca como confiável e conecta.
    Q_INVOKABLE void connectTo(const QString &path);
    Q_INVOKABLE void disconnectFrom(const QString &path);
    Q_INVOKABLE void forget(const QString &path);
    // Esquece todos os controles pareados (Dessincronizar controles).
    Q_INVOKABLE int forgetControllers();

    // Para os testes: tipo pelo ícone e pela classe do BlueZ.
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
