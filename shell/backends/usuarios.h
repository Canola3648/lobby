// Usuarios: contas do aparelho (Configurações > Usuários) pelo
// AccountsService. Criar e remover passam pelo polkit (cartão de senha).
#pragma once

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <functional>

class QQmlEngine;
class QJSEngine;
class QDBusMessage;

class Usuarios : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ login, nome, uid, administrador, eu }]
    Q_PROPERTY(QVariantList lista READ lista NOTIFY listaChanged)
    Q_PROPERTY(bool disponivel READ disponivel CONSTANT)
    Q_PROPERTY(bool ocupado READ ocupado NOTIFY ocupadoChanged)

public:
    explicit Usuarios(QObject *parent);
    static Usuarios *instancia();
    static Usuarios *create(QQmlEngine *, QJSEngine *);

    QVariantList lista() const { return m_lista; }
    bool disponivel() const { return m_disponivel; }
    bool ocupado() const { return m_ocupado; }

    Q_INVOKABLE void atualizar();
    Q_INVOKABLE void criar(const QString &login, const QString &nome, const QString &senha, bool administrador);
    Q_INVOKABLE void remover(int uid, bool apagarArquivos);
    // Login válido no Linux (minúsculas, números, - e _; começa com letra).
    Q_INVOKABLE static bool loginValido(const QString &login);

signals:
    void listaChanged();
    void ocupadoChanged();
    void concluido(bool ok, const QString &mensagem);

private:
    void chamar(const QDBusMessage &msg, std::function<void(const QDBusMessage &)> sucesso);
    void terminar(bool ok, const QString &mensagem);
    QVariantList m_lista;
    bool m_disponivel = false;
    bool m_ocupado = false;
};
