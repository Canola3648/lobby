// Social: o Serviço online do Lobby, feito sobre o TermChat (P2P pelo Tor,
// sem servidor). O núcleo roda à parte, no termchatd (serviço systemd do
// usuário), e o shell fala com ele por um socket Unix com uma linha JSON
// por pedido/evento (third_party/termchat/docs/DAEMON.md). Assim um problema
// no chat não derruba o compositor, e o Tor continua ligado se o shell reiniciar.
//
// O cofre do TermChat abre sozinho ao chegar na Home, sem nunca pedir senha:
// a senha é uma chave aleatória guardada num arquivo que só o usuário lê
// (0600), como uma chave SSH sem senha. O ID do usuário (LB-...) é derivado
// da chave de identidade do cofre.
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
    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY currentStateChanged)
    // "semServico", "trancado", "offline", "conectando", "online" ou "erro".
    Q_PROPERTY(QString currentState READ currentState NOTIFY currentStateChanged)
    Q_PROPERTY(int progressValue READ progressValue NOTIFY currentStateChanged)
    // Texto para a tela ("Conectando (45%)", "Online"...).
    Q_PROPERTY(QString stateText READ stateText NOTIFY currentStateChanged)
    Q_PROPERTY(bool vaultExists READ vaultExists NOTIFY currentStateChanged)
    // ID completo para os amigos adicionarem (tc1:...), vazio até o Tor publicar o endereço.
    Q_PROPERTY(QString myId READ myId NOTIFY currentStateChanged)
    // Amigos aceitos e pedidos (pending_out/pending_in), como QVariantMap:
    // id, nome, tcId, estado, online, naoLidas, naFila.
    Q_PROPERTY(QVariantList friends READ friends NOTIFY friendsChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY friendsChanged)
    Q_PROPERTY(int unread READ unread NOTIFY friendsChanged)
    Q_PROPERTY(bool opening READ opening NOTIFY openingChanged)
    // Chave de identidade (hex) do cofre aberto.
    Q_PROPERTY(QString myKey READ myKey NOTIFY currentStateChanged)

public:
    // socket: vazio = o padrão (caminhoDoSocket); os testes passam outro.
    explicit Social(QObject *parent, const QString &socket = QString());
    ~Social() override;
    static Social *instance();
    static Social *create(QQmlEngine *, QJSEngine *);

    bool isAvailable() const { return m_currentState != QLatin1String("noService"); }
    QString currentState() const { return m_currentState; }
    int progressValue() const { return m_progressValue; }
    QString stateText() const;
    bool vaultExists() const { return m_vaultExists; }
    QString myId() const { return m_myId; }
    QVariantList friends() const { return m_friends; }
    QVariantList requests() const { return m_requests; }
    int unread() const;
    bool opening() const { return m_opening; }
    QString myKey() const { return m_myKey; }
    // Só testes: o termchatd --teste-direto responde a porta onde escuta.
    int directPort() const { return m_directPort; }

    // Abre o cofre com a chave guardada (cria cofre e chave na primeira vez).
    // Cofre que a chave não abre (ex.: criado antes com a senha do Linux):
    // fica guardado como está e o Lobby cria um cofre novo, com outro nome
    // ("lobby-2", ...), em vez de pedir senha.
    Q_INVOKABLE void connectTo();
    // Alguma tela pede para ficar online (o Main conecta).
    Q_INVOKABLE void requestInput() { emit inputRequested(); }
    Q_INVOKABLE void exit();
    // nome: como o amigo aparece aqui até ele mandar o perfil (o TermChat exige um).
    Q_INVOKABLE void addFriend(const QString &tcId, const QString &name, const QString &note = QString());
    Q_INVOKABLE void accept(const QString &id);
    Q_INVOKABLE void reject(const QString &id);
    Q_INVOKABLE void unregister(const QString &id);
    Q_INVOKABLE void send(const QString &id, const QString &caption);
    // Pede o histórico; chega em historicoChegou(id, mensagens).
    Q_INVOKABLE void requestHistory(const QString &id, int max = 100);
    Q_INVOKABLE void markRead(const QString &id);
    Q_INVOKABLE QVariantMap friendInfo(const QString &id) const;
    // Trocar IDs sem digitar 113 caracteres no controle: o meu vai para um
    // .txt em Downloads; os .txt de Downloads com um ID tc1: viram opções.
    Q_INVOKABLE QString exportMyId();
    // [{ arquivo, nome, id }] (nome = o do arquivo, sem "ID do Lobby - " e .txt)
    Q_INVOKABLE QVariantList idsInDownloads() const;
    Q_INVOKABLE static QString extractId(const QString &caption);
    // Cor do círculo do amigo (o perfil com avatar chega na Fase 4).
    Q_INVOKABLE static QColor friendColor(const QString &id);

    // "LB-0000-0000-0000" a partir da chave de identidade (hex).
    static QString shortId(const QString &hexKey);
    // Arquivo da chave do cofre ($XDG_DATA_HOME/lblaunch/online/chave-do-cofre).
    static QString keyFile();
    // Nome do cofre em uso (arquivo "perfil" ao lado da chave; padrão "lobby").
    static QString profileInUse();
    // Lê a chave; sem arquivo e com criar, gera 32 bytes aleatórios e grava (0600).
    static QString vaultKey(bool create);
    static QString socketPath();

signals:
    void currentStateChanged();
    void friendsChanged();
    void openingChanged();
    // mensagens: msgId, minha (bool), quando (ms), estado, texto
    void historyArrived(const QString &id, const QVariantList &messages);
    void receivedMessage(const QString &id, const QString &name, const QString &caption);
    void messageChanged(const QString &id, const QString &msgId, const QString &currentState);
    void requestReceived(const QString &id, const QString &name);
    void onlineFriend(const QString &id, const QString &name);
    void failed(const QString &message);
    void inputRequested();
    void signedIn();

private:
    using Response = std::function<void(const QJsonObject &)>;
    void request(QJsonObject currentRequest, Response response = {});
    void connected();
    void disconnected();
    void readLines();
    void event(const QJsonObject &ev);
    void updateState(const QJsonObject &obj);
    void updateFriends();
    void setCurrentState(const QString &currentState, int progressValue = 0);
    void setOpening(bool a);
    void requestError(const QJsonObject &resp);
    void rememberKey(const QString &hexKey);
    void openVault(const QString &key);
    void newVault();
    QString m_profile = profileInUse();
    void afterOpen(const QJsonObject &r);

    QString m_path;
    QLocalSocket m_socket;
    QTimer m_reconnect;
    QByteArray m_buffer;
    int m_nextId = 1;
    QHash<int, Response> m_waiting;
    QString m_currentState = QStringLiteral("noService");
    int m_progressValue = 0;
    bool m_vaultExists = false;
    bool m_opening = false;
    QString m_myId;
    QString m_myKey;
    int m_directPort = 0;
    QVariantList m_friends;
    QVariantList m_requests;
};
