// Redes: Wi-Fi pelo NetworkManager (lista de redes, conectar, esquecer) e
// o rádio sem fio (usado pelo modo avião). Sem placa Wi-Fi, "wifiDisponivel"
// fica false e a interface mostra só o cabo.
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

class Redes : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool wifiDisponivel READ wifiDisponivel NOTIFY mudou)
    Q_PROPERTY(bool wifiLigado READ wifiLigado NOTIFY mudou)
    // [{ ssid, sinal (0..100), seguranca ("WPA2-PSK"...), protegida, conectada, salva, suportada }]
    Q_PROPERTY(QVariantList redes READ redes NOTIFY mudou)
    // Segurança da rede Wi-Fi em uso ("" se não houver).
    Q_PROPERTY(QString segurancaAtual READ segurancaAtual NOTIFY mudou)
    Q_PROPERTY(bool conectando READ conectando NOTIFY conectandoChanged)

public:
    explicit Redes(QObject *parent);
    static Redes *instancia();
    static Redes *create(QQmlEngine *, QJSEngine *);

    bool wifiDisponivel() const { return !m_dispositivo.isEmpty(); }
    bool wifiLigado() const { return m_wifiLigado; }
    QVariantList redes() const { return m_redes; }
    QString segurancaAtual() const { return m_segurancaAtual; }
    bool conectando() const { return m_conectando; }

    Q_INVOKABLE void atualizar();
    Q_INVOKABLE void procurar();
    Q_INVOKABLE void ligarWifi(bool ligado);
    // Rede salva: ativa. Nova: cria com a senha (vazia para rede aberta).
    Q_INVOKABLE void conectar(const QString &ssid, const QString &senha);
    Q_INVOKABLE void esquecer(const QString &ssid);
    Q_INVOKABLE void desconectar();

    // Para os testes: texto da segurança pelos flags do ponto de acesso.
    static QString descreverSeguranca(uint flags, uint wpa, uint rsn, bool *suportada = nullptr);

signals:
    void mudou();
    void conectandoChanged();
    void conexaoConcluida(bool ok, const QString &mensagem);

private slots:
    void estadoDaAtivacao(uint estado, uint motivo);

private:
    QString caminhoSalvo(const QString &ssid) const;
    void terminarConexao(bool ok, const QString &mensagem);

    QString m_dispositivo;
    bool m_wifiLigado = false;
    QVariantList m_redes;
    QString m_segurancaAtual;
    bool m_conectando = false;
    QString m_ativacao;
    QString m_ssidConectando;
};
