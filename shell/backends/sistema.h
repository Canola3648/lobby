// Sistema: data e hora, fuso horário (timedated), apelido do aparelho
// (hostnamed) e layout do teclado físico (localed). As mudanças passam pelo
// polkit, que pede a senha do administrador no cartão do Lobby.
#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>
#include <functional>

class QQmlEngine;
class QJSEngine;
class QDBusMessage;

class Sistema : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString fuso READ fuso NOTIFY mudou)             // "America/Sao_Paulo"
    Q_PROPERTY(QString fusoLegivel READ fusoLegivel NOTIFY mudou) // "(UTC-03:00) Sao Paulo"
    Q_PROPERTY(bool horaAutomatica READ horaAutomatica NOTIFY mudou)
    Q_PROPERTY(QString apelidoAparelho READ apelidoAparelho NOTIFY mudou)
    Q_PROPERTY(QString teclado READ teclado NOTIFY mudou)       // layout XKB: "br", "us"...
    Q_PROPERTY(bool ocupado READ ocupado NOTIFY ocupadoChanged)

public:
    explicit Sistema(QObject *parent);
    static Sistema *instancia();
    static Sistema *create(QQmlEngine *, QJSEngine *);

    QString fuso() const { return m_fuso; }
    QString fusoLegivel() const { return descreverFuso(m_fuso); }
    bool horaAutomatica() const { return m_ntp; }
    QString apelidoAparelho() const { return m_apelido; }
    QString teclado() const { return m_teclado; }
    bool ocupado() const { return m_ocupado; }

    Q_INVOKABLE void atualizar();
    Q_INVOKABLE QStringList fusos() const;
    Q_INVOKABLE void definirFuso(const QString &fuso);
    Q_INVOKABLE void definirHoraAutomatica(bool automatica);
    // Data e hora locais escolhidas à mão (desliga a hora automática antes).
    Q_INVOKABLE void definirDataHora(int ano, int mes, int dia, int hora, int minuto);
    Q_INVOKABLE void definirApelido(const QString &apelido);
    Q_INVOKABLE void definirTeclado(const QString &layout);

    static QString descreverFuso(const QString &fuso);
    Q_INVOKABLE QString legivel(const QString &fuso) const { return descreverFuso(fuso); }

signals:
    void mudou();
    void ocupadoChanged();
    void concluido(bool ok, const QString &mensagem);

private:
    void chamar(const QDBusMessage &msg, const QString &sucesso, std::function<void()> depois = {});
    QString m_fuso;
    bool m_ntp = false;
    QString m_apelido;
    QString m_teclado;
    bool m_ocupado = false;
};
