// Configuracoes: preferências do Lobby que não pertencem a um serviço do
// sistema (tema, bloqueio, modo repouso, notificações, controles...).
// Guardadas em ~/.config/Lobby/lblaunch.ini, junto com o perfil do Usuario.
#pragma once

#include <QHash>
#include <QObject>
#include <QVariant>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;
class QSettings;

class Configuracoes : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Muda a cada alteração. Em bindings, passe-a como segundo argumento para
    // o valor ser relido: Configuracoes.valor("x", Configuracoes.revisao).
    Q_PROPERTY(int revisao READ revisao NOTIFY mudou)
    // Atalhos para o que outras telas consultam o tempo todo.
    Q_PROPERTY(bool temaClaro READ temaClaro NOTIFY mudou)
    Q_PROPERTY(bool bloquearNoRepouso READ bloquearNoRepouso NOTIFY mudou)
    // Minutos sem uso até o modo repouso automático (0 = nunca).
    Q_PROPERTY(int repousoAutomatico READ repousoAutomatico NOTIFY mudou)
    Q_PROPERTY(QString versao READ versao CONSTANT)

public:
    explicit Configuracoes(QObject *parent);
    ~Configuracoes() override;
    static Configuracoes *instancia();
    static Configuracoes *create(QQmlEngine *, QJSEngine *);

    int revisao() const { return m_revisao; }
    bool temaClaro() const { return valor(QStringLiteral("tema")).toString() == QLatin1String("claro"); }
    bool bloquearNoRepouso() const { return valor(QStringLiteral("bloqueio/noRepouso")).toBool(); }
    int repousoAutomatico() const { return valor(QStringLiteral("repouso/automatico")).toInt(); }

    // Valor guardado, no mesmo tipo do padrão (o INI guarda tudo como texto).
    Q_INVOKABLE QVariant valor(const QString &chave, int revisao = 0) const;
    Q_INVOKABLE void definir(const QString &chave, const QVariant &valor);
    Q_INVOKABLE QVariant padrao(const QString &chave) const { return m_padroes.value(chave); }
    // Apaga as preferências do Lobby (o perfil e o primeiro boot ficam).
    Q_INVOKABLE void restaurarPadroes();

    QString versao() const;
    // Últimos avisos e erros do registro da sessão (mais recentes primeiro).
    Q_INVOKABLE QStringList historicoDeErros(int maximo = 50) const;
    // Para mostrar só o que o aparelho tem (ex.: /sys/class/nfc).
    Q_INVOKABLE bool existe(const QString &caminho) const;

signals:
    void mudou(const QString &chave);

private:
    QSettings *m_config;
    QHash<QString, QVariant> m_padroes;
    int m_revisao = 0;
};
