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

struct DesktopInput
{
    QString id;          // nome do arquivo sem .desktop
    QString name;
    QStringList command; // já sem os códigos %f, %u...
    QString icon;       // caminho do arquivo ou nome do tema
    QStringList categories;
    QString file;     // caminho do .desktop
    bool valid = false; // Type=Application, visível, com Exec
};

class Library : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // [{ id, nome, icone (url ou ""), cor }] em ordem de uso.
    Q_PROPERTY(QVariantList games READ games NOTIFY gamesChanged)
    Q_PROPERTY(int historyRevision READ historyRevision NOTIFY historyChanged)

public:
    Library(const QStringList &dataFolders, QObject *parent);
    static Library *instance();
    static Library *create(QQmlEngine *, QJSEngine *);

    QVariantList games() const { return m_games; }
    Q_INVOKABLE void refresh();
    // Comando para abrir (vazio se o id não existe).
    QStringList command(const QString &id) const;
    QString name(const QString &id) const;
    // Marca o uso (o jogo vai para o primeiro tile).
    Q_INVOKABLE void markUsed(const QString &id);

    // Histórico de jogo: tempo jogado por jogo, do último usado para o primeiro.
    // [{ id, nome, icone, cor, segundos }]. O argumento só serve para o QML
    // reavaliar quando "revisaoHistorico" muda.
    Q_INVOKABLE QVariantList history(int revision = 0) const;
    Q_INVOKABLE void deleteHistory();
    void registerTime(const QString &id, qint64 seconds);
    int historyRevision() const { return m_historyRevision; }

    // Opções do software: pacote, versão, origem, pasta de dados... Lento
    // (dpkg, apt-cache): roda em outra thread e chega por detalhesProntos.
    Q_INVOKABLE void loadDetails(const QString &id);
    // Remove o pacote (pkexec apt-get remove: pede a senha pelo cartão do
    // shell). Os dados salvos ficam na pasta pessoal.
    Q_INVOKABLE void uninstall(const QString &id, const QString &package);
    // Abrir este jogo pelo gamescope (só se ele estiver instalado).
    Q_INVOKABLE bool gamescopeInstalled() const;
    Q_INVOKABLE bool usesGamescope(const QString &id) const;
    Q_INVOKABLE void setGamescope(const QString &id, bool use);

    // Para os testes e para detalhes(): onde o jogo costuma guardar dados.
    static QString dataFolder(const QString &id, const QStringList &command, const QString &home);
    // "Versão instalada" e "candidata" da saída do apt-cache policy.
    static QPair<QString, QString> readPolicy(const QString &output);

    static DesktopInput readDesktop(const QByteArray &content, const QString &id);
    static QStringList clearCommand(const QString &exec);
    static bool isGame(const DesktopInput &e);
    // Pastas XDG de dados (XDG_DATA_HOME + XDG_DATA_DIRS + Flatpak).
    static QStringList defaultFolders();

signals:
    void gamesChanged();
    void historyChanged();
    void detailsReady(const QString &id, const QVariantMap &details);
    void uninstallDone(const QString &id, bool ok, const QString &message);

private:
    QString findIcon(const QString &name) const;
    QString iconColor(const QString &file);

    QStringList m_folders;
    QVariantList m_games;
    QHash<QString, DesktopInput> m_inputs;
    QHash<QString, QString> m_colors;
    QFileSystemWatcher m_watcher;
    int m_historyRevision = 0;
};
