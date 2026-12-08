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

    Q_PROPERTY(bool disponivel READ disponivel NOTIFY mudou)
    Q_PROPERTY(bool ligado READ ligado NOTIFY mudou)
    Q_PROPERTY(bool procurando READ procurando NOTIFY mudou)
    // [{ caminho, nome, tipo ("audio", "controle", "outro"), pareado, conectado }]
    Q_PROPERTY(QVariantList dispositivos READ dispositivos NOTIFY mudou)
    Q_PROPERTY(bool ocupado READ ocupado NOTIFY ocupadoChanged)

public:
    explicit Bluetooth(QObject *parent);
    static Bluetooth *instancia();
    static Bluetooth *create(QQmlEngine *, QJSEngine *);

    bool disponivel() const { return !m_adaptador.isEmpty(); }
    bool ligado() const { return m_ligado; }
    bool procurando() const { return m_procurando; }
    QVariantList dispositivos() const { return m_dispositivos; }
    bool ocupado() const { return m_ocupado; }

    Q_INVOKABLE void atualizar();
    Q_INVOKABLE void ligar(bool ligado);
    Q_INVOKABLE void procurar();
    Q_INVOKABLE void pararDeProcurar();
    // Pareia (se preciso), marca como confiável e conecta.
    Q_INVOKABLE void conectar(const QString &caminho);
    Q_INVOKABLE void desconectar(const QString &caminho);
    Q_INVOKABLE void esquecer(const QString &caminho);
    // Esquece todos os controles pareados (Dessincronizar controles).
    Q_INVOKABLE int esquecerControles();

    // Para os testes: tipo pelo ícone e pela classe do BlueZ.
    static QString tipoDoDispositivo(const QString &icone, uint classe);

signals:
    void mudou();
    void ocupadoChanged();
    void operacaoConcluida(bool ok, const QString &mensagem);

private slots:
    void algoMudou();

private:
    void definirOcupado(bool o);
    void registrarAgente();
    void chamar(const QString &caminho, const QString &iface, const QString &metodo, const QString &sucesso,
                std::function<void()> depois = {});
    QString m_adaptador;
    bool m_ligado = false;
    bool m_procurando = false;
    bool m_ocupado = false;
    QVariantList m_dispositivos;
    QTimer *m_atraso;
    QTimer *m_fimDaBusca;
};
