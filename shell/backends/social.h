// Social: Lobby's online service, built on TermChat (P2P over Tor, no server).
// The core runs separately, in termchatd (a systemd user service), and the shell
// talks to it through a Unix socket with one JSON line per request/event
// (third_party/termchat/docs/DAEMON.md). This way a problem in the chat does not
// take down the compositor, and Tor stays up if the shell restarts.
//
// The TermChat vault opens on its own when reaching Home, without ever asking for
// a password: the password is a random key kept in a file only the user can read
// (0600), like an SSH key without a passphrase. The user ID (LB-...) is derived
// from the vault's identity key.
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

    // termchatd answered (it is installed and running).
    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY currentStateChanged)
    // "noService", "locked", "offline", "connecting", "online" or "error".
    Q_PROPERTY(QString currentState READ currentState NOTIFY currentStateChanged)
    Q_PROPERTY(int progressValue READ progressValue NOTIFY currentStateChanged)
    // Text for the screen ("Connecting (45%)", "Online"...).
    Q_PROPERTY(QString stateText READ stateText NOTIFY currentStateChanged)
    Q_PROPERTY(bool vaultExists READ vaultExists NOTIFY currentStateChanged)
    // Full ID for friends to add (tc1:...), empty until Tor publishes the address.
    Q_PROPERTY(QString myId READ myId NOTIFY currentStateChanged)
    // Amigos aceitos e pedidos (pending_out/pending_in), como QVariantMap:
    // id, nome, tcId, estado, online, naoLidas, naFila.
    Q_PROPERTY(QVariantList friends READ friends NOTIFY friendsChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY friendsChanged)
    Q_PROPERTY(int unread READ unread NOTIFY friendsChanged)
    Q_PROPERTY(bool opening READ opening NOTIFY openingChanged)
    // Identity key (hex) of the open vault.
    Q_PROPERTY(QString myKey READ myKey NOTIFY currentStateChanged)

public:
    // socket: empty = the default (socket path); the tests pass another one.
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
    // Tests only: termchatd --teste-direto answers with the port it listens on.
    int directPort() const { return m_directPort; }

    // Opens the vault with the stored key (creates the vault and the key the
    // first time). A vault the key does not open (e.g. created before with the
    // Linux password) is kept as it is and Lobby creates a new vault, with
    // another name ("lobby-2", ...), instead of asking for a password.
    Q_INVOKABLE void connectTo();
    // Some screen asks to go online (Main connects).
    Q_INVOKABLE void requestInput() { emit inputRequested(); }
    Q_INVOKABLE void exit();
    // name: how the friend shows up here until they send their profile (TermChat
    // requires one).
    Q_INVOKABLE void addFriend(const QString &tcId, const QString &name, const QString &note = QString());
    Q_INVOKABLE void accept(const QString &id);
    Q_INVOKABLE void reject(const QString &id);
    Q_INVOKABLE void removeFriend(const QString &id);
    Q_INVOKABLE void send(const QString &id, const QString &caption);
    // Asks for the history; it arrives in historyArrived(id, messages).
    Q_INVOKABLE void requestHistory(const QString &id, int max = 100);
    Q_INVOKABLE void markRead(const QString &id);
    Q_INVOKABLE QVariantMap friendInfo(const QString &id) const;
    // Exchanging IDs without typing 113 characters on the controller: mine goes
    // to a .txt in Downloads; .txt files in Downloads with a tc1: ID become
    // options.
    Q_INVOKABLE QString exportMyId();
    // [{ file, name, id }] (name = the file's, without "Lobby ID - " and .txt)
    Q_INVOKABLE QVariantList idsInDownloads() const;
    Q_INVOKABLE static QString extractId(const QString &caption);
    // Color of the friend's circle (the profile with an avatar arrives in Phase
    // 4).
    Q_INVOKABLE static QColor friendColor(const QString &id);

    // "LB-0000-0000-0000" from the identity key (hex).
    static QString shortId(const QString &hexKey);
    // Vault key file ($XDG_DATA_HOME/lblaunch/online/vault-key).
    static QString keyFile();
    // Name of the vault in use ("profile" file next to the key; default
    // "lobby").
    static QString profileInUse();
    // Reads the key; without the file and with create, generates 32 random bytes
    // and writes them (0600).
    static QString vaultKey(bool create);
    static QString socketPath();

signals:
    void currentStateChanged();
    void friendsChanged();
    void openingChanged();
    // messages: msgId, mine (bool), when (ms), state, text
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
