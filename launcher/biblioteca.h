// Biblioteca: jogos e apps instalados, lidos dos atalhos .desktop das pastas
// XDG (inclui os criados pela Steam e pelo Flatpak). Vira os tiles da Home,
// do mais recente para o mais antigo. Steam só existe no x64; no ARM os
// atalhos dela simplesmente não aparecem.
#pragma once

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

struct EntradaDesktop
{
    QString id;          // nome do arquivo sem .desktop
    QString nome;
    QStringList comando; // já sem os códigos %f, %u...
    QString icone;       // caminho do arquivo ou nome do tema
    QStringList categorias;
    QString arquivo;     // caminho do .desktop
    bool valida = false; // Type=Application, visível, com Exec
};

class Biblioteca : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ id, nome, icone (url ou ""), cor }] em ordem de uso.
    Q_PROPERTY(QVariantList jogos READ jogos NOTIFY jogosChanged)
    Q_PROPERTY(int revisaoHistorico READ revisaoHistorico NOTIFY historicoChanged)

public:
    Biblioteca(const QStringList &pastasDeDados, QObject *parent);
    static Biblioteca *instancia();
    static Biblioteca *create(QQmlEngine *, QJSEngine *);

    QVariantList jogos() const { return m_jogos; }
    Q_INVOKABLE void atualizar();
    // Comando para abrir (vazio se o id não existe).
    QStringList comando(const QString &id) const;
    QString nome(const QString &id) const;
    // Marca o uso (o jogo vai para o primeiro tile).
    Q_INVOKABLE void marcarUso(const QString &id);

    // Histórico de jogo: tempo jogado por jogo, do último usado para o primeiro.
    // [{ id, nome, icone, cor, segundos }]. O argumento só serve para o QML
    // reavaliar quando "revisaoHistorico" muda.
    Q_INVOKABLE QVariantList historico(int revisao = 0) const;
    Q_INVOKABLE void apagarHistorico();
    void registrarTempo(const QString &id, qint64 segundos);
    int revisaoHistorico() const { return m_revisaoHistorico; }

    // Opções do software: pacote, versão, origem, pasta de dados... Lento
    // (dpkg, apt-cache): roda em outra thread e chega por detalhesProntos.
    Q_INVOKABLE void carregarDetalhes(const QString &id);
    // Remove o pacote (pkexec apt-get remove: pede a senha pelo cartão do
    // shell). Os dados salvos ficam na pasta pessoal.
    Q_INVOKABLE void desinstalar(const QString &id, const QString &pacote);
    // Abrir este jogo pelo gamescope (só se ele estiver instalado).
    Q_INVOKABLE bool gamescopeInstalado() const;
    Q_INVOKABLE bool usaGamescope(const QString &id) const;
    Q_INVOKABLE void definirGamescope(const QString &id, bool usar);

    // Para os testes e para detalhes(): onde o jogo costuma guardar dados.
    static QString pastaDeDados(const QString &id, const QStringList &comando, const QString &home);
    // "Versão instalada" e "candidata" da saída do apt-cache policy.
    static QPair<QString, QString> lerPolicy(const QString &saida);

    static EntradaDesktop lerDesktop(const QByteArray &conteudo, const QString &id);
    static QStringList limparComando(const QString &exec);
    static bool ehJogo(const EntradaDesktop &e);
    // Pastas XDG de dados (XDG_DATA_HOME + XDG_DATA_DIRS + Flatpak).
    static QStringList pastasPadrao();

signals:
    void jogosChanged();
    void historicoChanged();
    void detalhesProntos(const QString &id, const QVariantMap &detalhes);
    void desinstalacaoConcluida(const QString &id, bool ok, const QString &mensagem);

private:
    QString acharIcone(const QString &nome) const;
    QString corDoIcone(const QString &arquivo);

    QStringList m_pastas;
    QVariantList m_jogos;
    QHash<QString, EntradaDesktop> m_entradas;
    QHash<QString, QString> m_cores;
    QFileSystemWatcher m_vigia;
    int m_revisaoHistorico = 0;
};
