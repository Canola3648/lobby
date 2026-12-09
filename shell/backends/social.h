// Social: o Serviço online do Lobby, feito sobre o TermChat (P2P pelo Tor,
// sem servidor). O núcleo roda à parte, no termchatd (serviço systemd do
// usuário), e o shell fala com ele por um socket Unix com uma linha JSON
// por pedido/evento (third_party/termchat/docs/DAEMON.md). Assim um problema
// no chat não derruba o compositor, e o Tor continua ligado se o shell reiniciar.
//
// O cofre do TermChat ("lobby") abre sozinho ao chegar na Home, com uma
// chave aleatória guardada num arquivo que só o usuário lê (0600), como uma
// chave SSH sem senha. O ID do usuário (LB-...) é derivado da chave do cofre.
#pragma once

#include <QColor>
#include <QHash>
#include <QJsonObject>
#include <QLocalSocket>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <functional>

class QQmlEngine;
class QJSEngine;

class Social : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // O termchatd respondeu (está instalado e rodando).
    Q_PROPERTY(bool disponivel READ disponivel NOTIFY estadoChanged)
    // "semServico", "trancado", "offline", "conectando", "online" ou "erro".
    Q_PROPERTY(QString estado READ estado NOTIFY estadoChanged)
    Q_PROPERTY(int progresso READ progresso NOTIFY estadoChanged)
    // Texto para a tela ("Conectando (45%)", "Online"...).
    Q_PROPERTY(QString textoEstado READ textoEstado NOTIFY estadoChanged)
    Q_PROPERTY(bool cofreExiste READ cofreExiste NOTIFY estadoChanged)
    // ID completo para os amigos adicionarem (tc1:...), vazio até o Tor publicar o endereço.
    Q_PROPERTY(QString meuId READ meuId NOTIFY estadoChanged)
    // Amigos aceitos e pedidos (pending_out/pending_in), como QVariantMap:
    // id, nome, tcId, estado, online, naoLidas, naFila.
    Q_PROPERTY(QVariantList amigos READ amigos NOTIFY amigosChanged)
    Q_PROPERTY(QVariantList pedidos READ pedidos NOTIFY amigosChanged)
    Q_PROPERTY(int naoLidas READ naoLidas NOTIFY amigosChanged)
    Q_PROPERTY(bool abrindo READ abrindo NOTIFY abrindoChanged)
    // Chave de identidade (hex) do cofre aberto.
    Q_PROPERTY(QString minhaChave READ minhaChave NOTIFY estadoChanged)

public:
    // socket: vazio = o padrão (caminhoDoSocket); os testes passam outro.
    explicit Social(QObject *parent, const QString &socket = QString());
    ~Social() override;
    static Social *instancia();
    static Social *create(QQmlEngine *, QJSEngine *);

    bool disponivel() const { return m_estado != QLatin1String("semServico"); }
    QString estado() const { return m_estado; }
    int progresso() const { return m_progresso; }
    QString textoEstado() const;
    bool cofreExiste() const { return m_cofreExiste; }
    QString meuId() const { return m_meuId; }
    QVariantList amigos() const { return m_amigos; }
    QVariantList pedidos() const { return m_pedidos; }
    int naoLidas() const;
    bool abrindo() const { return m_abrindo; }
    QString minhaChave() const { return m_minhaChave; }
    // Só testes: o termchatd --teste-direto responde a porta onde escuta.
    int portaDireta() const { return m_portaDireta; }

    // Abre o cofre com a chave guardada (cria cofre e chave na primeira vez).
    // Cofre criado antes com a senha do Linux (sem a chave): pede essa senha
    // uma única vez (precisaSenhaAntiga) e entrarComSenhaAntiga troca a senha
    // do cofre pela chave.
    Q_INVOKABLE void conectar();
    Q_INVOKABLE void entrarComSenhaAntiga(const QString &antiga);
    // Alguma tela pede para ficar online (o Main conecta).
    Q_INVOKABLE void pedirEntrada() { emit entradaPedida(); }
    Q_INVOKABLE void sair();
    // nome: como o amigo aparece aqui até ele mandar o perfil (o TermChat exige um).
    Q_INVOKABLE void adicionar(const QString &tcId, const QString &nome, const QString &recado = QString());
    Q_INVOKABLE void aceitar(const QString &id);
    Q_INVOKABLE void recusar(const QString &id);
    Q_INVOKABLE void remover(const QString &id);
    Q_INVOKABLE void enviar(const QString &id, const QString &texto);
    // Pede o histórico; chega em historicoChegou(id, mensagens).
    Q_INVOKABLE void pedirHistorico(const QString &id, int maximo = 100);
    Q_INVOKABLE void marcarLido(const QString &id);
    Q_INVOKABLE QVariantMap amigo(const QString &id) const;
    // Trocar IDs sem digitar 113 caracteres no controle: o meu vai para um
    // .txt em Downloads; os .txt de Downloads com um ID tc1: viram opções.
    Q_INVOKABLE QString exportarMeuId();
    // [{ arquivo, nome, id }] (nome = o do arquivo, sem "ID do Lobby - " e .txt)
    Q_INVOKABLE QVariantList idsNosDownloads() const;
    Q_INVOKABLE static QString extrairId(const QString &texto);
    // Cor do círculo do amigo (o perfil com avatar chega na Fase 4).
    Q_INVOKABLE static QColor corDoAmigo(const QString &id);

    // "LB-0000-0000-0000" a partir da chave de identidade (hex).
    static QString idCurto(const QString &chaveHex);
    // Senha do cofre a partir da senha do usuário (o cofre exige 8 caracteres).
    // Só para abrir cofres antigos, criados com a senha do Linux.
    static QString senhaDoCofre(const QString &senha);
    // Arquivo da chave do cofre ($XDG_DATA_HOME/lblaunch/online/chave-do-cofre).
    static QString arquivoDaChave();
    // Lê a chave; sem arquivo e com criar, gera 32 bytes aleatórios e grava (0600).
    static QString chaveDoCofre(bool criar);
    static QString caminhoDoSocket();

signals:
    void estadoChanged();
    void amigosChanged();
    void abrindoChanged();
    // mensagens: msgId, minha (bool), quando (ms), estado, texto
    void historicoChegou(const QString &id, const QVariantList &mensagens);
    void mensagemRecebida(const QString &id, const QString &nome, const QString &texto);
    void mensagemMudou(const QString &id, const QString &msgId, const QString &estado);
    void pedidoRecebido(const QString &id, const QString &nome);
    void amigoOnline(const QString &id, const QString &nome);
    void falhou(const QString &mensagem);
    void senhaErrada(const QString &mensagem);
    void precisaSenhaAntiga();
    void entradaPedida();
    void entrou();

private:
    using Resposta = std::function<void(const QJsonObject &)>;
    void pedir(QJsonObject pedido, Resposta resposta = {});
    void conectou();
    void desconectou();
    void lerLinhas();
    void evento(const QJsonObject &ev);
    void atualizarEstado(const QJsonObject &obj);
    void atualizarAmigos();
    void setEstado(const QString &estado, int progresso = 0);
    void setAbrindo(bool a);
    void erroDoPedido(const QJsonObject &resp);
    void lembrarChave(const QString &chaveHex);
    void abrirCofre(const QString &chave);
    void depoisDeAbrir(const QJsonObject &r);

    QString m_caminho;
    QLocalSocket m_socket;
    QTimer m_reconectar;
    QByteArray m_buffer;
    int m_proximoId = 1;
    QHash<int, Resposta> m_esperando;
    QString m_estado = QStringLiteral("semServico");
    int m_progresso = 0;
    bool m_cofreExiste = false;
    bool m_abrindo = false;
    QString m_meuId;
    QString m_minhaChave;
    int m_portaDireta = 0;
    QVariantList m_amigos;
    QVariantList m_pedidos;
};
