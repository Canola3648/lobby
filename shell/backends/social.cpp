#include "social.h"
#include "user.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QDebug>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QRegularExpression>
#include <QtEndian>


Social::Social(QObject *parent, const QString &socket)
    : QObject(parent)
    , m_path(socket.isEmpty() ? socketPath() : socket)
{
    connect(&m_socket, &QLocalSocket::connected, this, &Social::connected);
    connect(&m_socket, &QLocalSocket::disconnected, this, &Social::disconnected);
    connect(&m_socket, &QLocalSocket::readyRead, this, &Social::readLines);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState)
            disconnected();
    });
    // Sem o termchatd (não instalado, ainda subindo ou reiniciando): tenta de novo.
    m_reconnect.setSingleShot(true);
    m_reconnect.setInterval(3000);
    connect(&m_reconnect, &QTimer::timeout, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState)
            m_socket.connectToServer(m_path);
    });
    // O apelido do Lobby é o nome que os amigos veem.
    connect(User::instance(), &User::profileChanged, this, [this] {
        if (m_currentState != QLatin1String("noService") && m_currentState != QLatin1String("locked"))
            request({ { QStringLiteral("op"), QStringLiteral("set_setting") },
                    { QStringLiteral("key"), QStringLiteral("nickname") },
                    { QStringLiteral("value"), User::instance()->nickname() } });
    });
    if (qEnvironmentVariableIntValue("LBLAUNCH_NO_SOCIAL") == 0)
        m_socket.connectToServer(m_path);
}

Social::~Social()
{
    // O socket fecha depois dos outros membros: nada de slots no meio da destruição.
    m_socket.disconnect(this);
    m_waiting.clear();
}

Social *Social::instance()
{
    static Social *single = new Social(nullptr);
    return single;
}

Social *Social::create(QQmlEngine *, QJSEngine *)
{
    auto *s = instance();
    QJSEngine::setObjectOwnership(s, QJSEngine::CppOwnership);
    return s;
}

QString Social::socketPath()
{
    if (const QString p = qEnvironmentVariable("LBLAUNCH_TERMCHAT_SOCKET"); !p.isEmpty())
        return p;
    const QString rt = qEnvironmentVariable("XDG_RUNTIME_DIR");
    return rt.isEmpty() ? QStringLiteral("/tmp/termchat-%1/termchatd.sock").arg(getuid())
                        : rt + QStringLiteral("/termchat/termchatd.sock");
}

QString Social::shortId(const QString &hexKey)
{
    const QByteArray key = QByteArray::fromHex(hexKey.toLatin1());
    if (key.isEmpty())
        return QString();
    const QByteArray h = QCryptographicHash::hash(QByteArrayLiteral("Lobby-ID-v1") + key, QCryptographicHash::Sha256);
    const quint64 n = qFromBigEndian<quint64>(h.constData()) % 1000000000000ULL;
    const QString d = QStringLiteral("%1").arg(n, 12, 10, QLatin1Char('0'));
    return QStringLiteral("LB-%1-%2-%3").arg(d.mid(0, 4), d.mid(4, 4), d.mid(8, 4));
}

QString Social::stateText() const
{
    if (m_currentState == QLatin1String("noService")) return QStringLiteral("Serviço online indisponível");
    if (m_currentState == QLatin1String("locked")) return QStringLiteral("Desconectado");
    if (m_currentState == QLatin1String("connecting")) return QStringLiteral("Conectando (%1%)").arg(m_progressValue);
    if (m_currentState == QLatin1String("online")) return QStringLiteral("Online");
    if (m_currentState == QLatin1String("error")) return QStringLiteral("Erro na conexão");
    return QStringLiteral("Offline");
}

int Social::unread() const
{
    int n = 0;
    for (const QVariant &a : m_friends)
        n += a.toMap().value(QStringLiteral("unread")).toInt();
    return n;
}

void Social::setCurrentState(const QString &currentState, int progressValue)
{
    if (currentState == m_currentState && progressValue == m_progressValue)
        return;
    m_currentState = currentState;
    m_progressValue = progressValue;
    emit currentStateChanged();
}

void Social::setOpening(bool a)
{
    if (a == m_opening)
        return;
    m_opening = a;
    emit openingChanged();
}

// --- Socket ------------------------------------------------------------------

void Social::request(QJsonObject currentRequest, Response response)
{
    if (m_socket.state() != QLocalSocket::ConnectedState) {
        if (response)
            response({ { QStringLiteral("ok"), false }, { QStringLiteral("error"), QStringLiteral("io") },
                       { QStringLiteral("message"), QStringLiteral("O Serviço online não está rodando.") } });
        return;
    }
    const int id = m_nextId++;
    currentRequest.insert(QStringLiteral("id"), id);
    if (response)
        m_waiting.insert(id, std::move(response));
    m_socket.write(QJsonDocument(currentRequest).toJson(QJsonDocument::Compact) + '\n');
}

void Social::connected()
{
    m_buffer.clear();
    request({ { QStringLiteral("op"), QStringLiteral("check") }, { QStringLiteral("profile"), m_profile } },
          [this](const QJsonObject &r) {
              m_vaultExists = r.value(QStringLiteral("vault_exists")).toBool();
              emit currentStateChanged();
          });
    request({ { QStringLiteral("op"), QStringLiteral("status") } }, [this](const QJsonObject &r) {
        updateState(r);
        if (m_currentState != QLatin1String("locked"))
            updateFriends();
    });
}

void Social::disconnected()
{
    // Respostas que não vão chegar.
    const auto pending = std::exchange(m_waiting, {});
    for (const Response &r : pending)
        r({ { QStringLiteral("ok"), false }, { QStringLiteral("error"), QStringLiteral("io") },
            { QStringLiteral("message"), QStringLiteral("O Serviço online parou.") } });
    setOpening(false);
    setCurrentState(QStringLiteral("noService"));
    m_myId.clear();
    m_myKey.clear();
    if (!m_friends.isEmpty() || !m_requests.isEmpty()) {
        m_friends.clear();
        m_requests.clear();
        emit friendsChanged();
    }
    m_reconnect.start();
}

void Social::readLines()
{
    m_buffer += m_socket.readAll();
    int endPos;
    while ((endPos = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray row = m_buffer.left(endPos);
        m_buffer.remove(0, endPos + 1);
        const QJsonObject obj = QJsonDocument::fromJson(row).object();
        if (obj.isEmpty())
            continue;
        if (obj.contains(QStringLiteral("ev"))) {
            event(obj);
        } else if (const auto r = m_waiting.take(obj.value(QStringLiteral("id")).toInt())) {
            r(obj);
        }
    }
}

// --- Estado e amigos ------------------------------------------------------------

void Social::updateState(const QJsonObject &obj)
{
    const QString s = obj.value(QStringLiteral("state")).toString();
    QString currentState = QStringLiteral("offline");
    if (s == QLatin1String("locked")) currentState = QStringLiteral("locked");
    else if (s == QLatin1String("starting") || s == QLatin1String("bootstrap")) currentState = QStringLiteral("connecting");
    else if (s == QLatin1String("online")) currentState = QStringLiteral("online");
    else if (s == QLatin1String("error")) currentState = QStringLiteral("error");
    if (obj.contains(QStringLiteral("my_id")))
        m_myId = obj.value(QStringLiteral("my_id")).toString();
    if (currentState == QLatin1String("locked"))
        m_myId.clear();
    rememberKey(obj.value(QStringLiteral("contact_id")).toString());
    setCurrentState(currentState, obj.value(QStringLiteral("progress")).toInt());
    emit currentStateChanged(); // meuId pode ter mudado sozinho
}

void Social::rememberKey(const QString &hexKey)
{
    if (!hexKey.isEmpty())
        m_myKey = hexKey;
    const QString id = shortId(hexKey);
    if (!id.isEmpty())
        User::instance()->setKeyId(id);
}

void Social::updateFriends()
{
    request({ { QStringLiteral("op"), QStringLiteral("friends") } }, [this](const QJsonObject &r) {
        if (!r.value(QStringLiteral("ok")).toBool())
            return;
        QVariantList friends, requests;
        const QJsonArray list = r.value(QStringLiteral("friends")).toArray();
        for (const QJsonValue &v : list) {
            const QJsonObject f = v.toObject();
            const QString currentState = f.value(QStringLiteral("state")).toString();
            const QVariantMap a {
                { QStringLiteral("id"), f.value(QStringLiteral("id")).toString() },
                { QStringLiteral("name"), f.value(QStringLiteral("nick")).toString() },
                { QStringLiteral("tcId"), f.value(QStringLiteral("tc_id")).toString() },
                { QStringLiteral("currentState"), currentState },
                { QStringLiteral("online"), f.value(QStringLiteral("online")).toBool() },
                { QStringLiteral("unread"), f.value(QStringLiteral("unread")).toInt() },
                { QStringLiteral("queued"), f.value(QStringLiteral("queued")).toInt() },
            };
            if (currentState == QLatin1String("accepted"))
                friends << a;
            else if (currentState == QLatin1String("pending_in") || currentState == QLatin1String("pending_out"))
                requests << a;
        }
        // Online primeiro, depois por nome.
        std::stable_sort(friends.begin(), friends.end(), [](const QVariant &a, const QVariant &b) {
            const QVariantMap x = a.toMap(), y = b.toMap();
            if (x.value(QStringLiteral("online")).toBool() != y.value(QStringLiteral("online")).toBool())
                return x.value(QStringLiteral("online")).toBool();
            return x.value(QStringLiteral("name")).toString().localeAwareCompare(y.value(QStringLiteral("name")).toString()) < 0;
        });
        if (friends != m_friends || requests != m_requests) {
            m_friends = friends;
            m_requests = requests;
            emit friendsChanged();
        }
    });
}

QVariantMap Social::friendInfo(const QString &id) const
{
    for (const QVariantList *l : { &m_friends, &m_requests })
        for (const QVariant &v : *l)
            if (v.toMap().value(QStringLiteral("id")).toString() == id)
                return v.toMap();
    return {};
}

void Social::event(const QJsonObject &ev)
{
    const QString type = ev.value(QStringLiteral("ev")).toString();
    const QString id = ev.value(QStringLiteral("id")).toString();
    if (type == QLatin1String("net")) {
        updateState(ev);
        return;
    }
    if (type == QLatin1String("message")) {
        const QString name = friendInfo(id).value(QStringLiteral("name")).toString();
        emit receivedMessage(id, name, ev.value(QStringLiteral("text")).toString());
    } else if (type == QLatin1String("message_state")) {
        emit messageChanged(id, ev.value(QStringLiteral("msg_id")).toString(), ev.value(QStringLiteral("state")).toString());
    } else if (type == QLatin1String("friend_request")) {
        const QString name = ev.value(QStringLiteral("friend")).toObject().value(QStringLiteral("nick")).toString();
        emit requestReceived(id, name);
    } else if (type == QLatin1String("friend_online")) {
        emit onlineFriend(id, friendInfo(id).value(QStringLiteral("name")).toString());
    }
    if (type != QLatin1String("log"))
        updateFriends();
}

void Social::requestError(const QJsonObject &resp)
{
    QString msg = resp.value(QStringLiteral("message")).toString();
    if (msg.isEmpty())
        msg = QStringLiteral("Não foi possível concluir (%1).").arg(resp.value(QStringLiteral("error")).toString());
    emit failed(msg);
}

// --- Ações -----------------------------------------------------------------------

QString Social::keyFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/lblaunch/online/vault-key");
}

QString Social::profileInUse()
{
    QFile f(QFileInfo(keyFile()).absolutePath() + QStringLiteral("/profile"));
    if (f.open(QIODevice::ReadOnly)) {
        const QString p = QString::fromUtf8(f.readAll()).trimmed();
        if (!p.isEmpty())
            return p;
    }
    return QStringLiteral("lobby");
}

QString Social::vaultKey(bool create)
{
    QFile f(keyFile());
    if (f.open(QIODevice::ReadOnly)) {
        const QString key = QString::fromLatin1(f.readAll()).trimmed();
        if (key.size() >= 32)
            return key;
    }
    if (!create)
        return {};
    // 32 bytes do gerador do sistema (getrandom), em base64 sem '=': 43 caracteres.
    QByteArray bytes(32, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(bytes.data()), bytes.size() / 4);
    const QString key = QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
    const QFileInfo info(f.fileName());
    QDir().mkpath(info.absolutePath());
    QFile::setPermissions(info.absolutePath(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QSaveFile s(f.fileName());
    // Permissão antes de escrever: a chave nunca fica legível por outros.
    if (!s.open(QIODevice::WriteOnly) || !s.setPermissions(QFile::ReadOwner | QFile::WriteOwner)
        || s.write(key.toLatin1() + '\n') < 0 || !s.commit()) {
        qWarning() << "Serviço online: não foi possível gravar" << f.fileName();
        return {};
    }
    return key;
}

void Social::connectTo()
{
    if (m_opening || m_currentState != QLatin1String("locked"))
        return;
    const QString key = vaultKey(!m_vaultExists);
    if (key.isEmpty() && !m_vaultExists)
        emit failed(QStringLiteral("Não foi possível criar a chave do Serviço online."));
    else if (key.isEmpty())
        newVault(); // cofre sem a chave (criado com a senha do Linux)
    else
        openVault(key);
}

void Social::newVault()
{
    // O cofre antigo fica no disco, intocado; o novo ganha o próximo nome livre.
    setOpening(true);
    request({ { QStringLiteral("op"), QStringLiteral("profiles") } }, [this](const QJsonObject &r) {
        setOpening(false);
        if (!r.value(QStringLiteral("ok")).toBool()) {
            requestError(r);
            return;
        }
        QStringList used;
        for (const QJsonValue &v : r.value(QStringLiteral("profiles")).toArray())
            used << v.toString();
        int n = 2;
        while (used.contains(QStringLiteral("lobby-%1").arg(n)))
            ++n;
        const QString newOne = QStringLiteral("lobby-%1").arg(n);
        const QString key = vaultKey(true);
        QSaveFile f(QFileInfo(keyFile()).absolutePath() + QStringLiteral("/profile"));
        if (key.isEmpty() || !f.open(QIODevice::WriteOnly) || f.write(newOne.toUtf8() + '\n') < 0 || !f.commit()) {
            emit failed(QStringLiteral("Não foi possível criar o cofre do Serviço online."));
            return;
        }
        qInfo() << "Serviço online: o cofre" << m_profile << "não abre com a chave; criando" << newOne;
        m_profile = newOne;
        m_vaultExists = false;
        openVault(key);
    });
}

void Social::openVault(const QString &key)
{
    setOpening(true);
    // Abrir o cofre leva cerca de 1 s (Argon2id); o termchatd responde depois.
    request({ { QStringLiteral("op"), m_vaultExists ? QStringLiteral("unlock") : QStringLiteral("create") },
            { QStringLiteral("profile"), m_profile },
            { QStringLiteral("password"), key },
            { QStringLiteral("nick"), User::instance()->nickname() } },
          [this](const QJsonObject &r) {
              setOpening(false);
              if (!r.value(QStringLiteral("ok")).toBool()) {
                  if (r.value(QStringLiteral("error")).toString() == QLatin1String("password"))
                      newVault(); // o cofre abre com outra senha
                  else
                      requestError(r);
                  return;
              }
              m_vaultExists = true;
              afterOpen(r);
          });
}

void Social::afterOpen(const QJsonObject &r)
{
    rememberKey(r.value(QStringLiteral("contact_id")).toString());
    m_myId = r.value(QStringLiteral("my_id")).toString();
    m_directPort = r.value(QStringLiteral("direct_port")).toInt();
    if (m_currentState == QLatin1String("locked"))
        setCurrentState(QStringLiteral("connecting"));
    emit currentStateChanged();
    if (r.contains(QStringLiteral("net_error"))) {
        setCurrentState(QStringLiteral("error"));
        emit failed(r.value(QStringLiteral("net_message")).toString());
    }
    updateFriends();
    emit signedIn();
}

void Social::exit()
{
    request({ { QStringLiteral("op"), QStringLiteral("lock") } });
}

void Social::addFriend(const QString &tcId, const QString &name, const QString &note)
{
    const QString n = name.trimmed().isEmpty() ? QStringLiteral("Amigo") : name.trimmed();
    QJsonObject p { { QStringLiteral("op"), QStringLiteral("add") }, { QStringLiteral("tc_id"), tcId.trimmed() },
                    { QStringLiteral("nick"), n } };
    if (!note.isEmpty())
        p.insert(QStringLiteral("note"), note);
    request(p, [this](const QJsonObject &r) {
        if (!r.value(QStringLiteral("ok")).toBool())
            requestError(r);
        updateFriends();
    });
}

void Social::accept(const QString &id)
{
    request({ { QStringLiteral("op"), QStringLiteral("accept") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &r) { if (!r.value(QStringLiteral("ok")).toBool()) requestError(r); updateFriends(); });
}

void Social::reject(const QString &id)
{
    request({ { QStringLiteral("op"), QStringLiteral("reject") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &r) { if (!r.value(QStringLiteral("ok")).toBool()) requestError(r); updateFriends(); });
}

void Social::unregister(const QString &id)
{
    request({ { QStringLiteral("op"), QStringLiteral("remove") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &r) { if (!r.value(QStringLiteral("ok")).toBool()) requestError(r); updateFriends(); });
}

void Social::send(const QString &id, const QString &caption)
{
    const QString t = caption.trimmed();
    if (t.isEmpty())
        return;
    request({ { QStringLiteral("op"), QStringLiteral("send") }, { QStringLiteral("contact"), id }, { QStringLiteral("text"), t } },
          [this, id](const QJsonObject &r) {
              if (!r.value(QStringLiteral("ok")).toBool())
                  requestError(r);
              requestHistory(id);
          });
}

void Social::requestHistory(const QString &id, int max)
{
    request({ { QStringLiteral("op"), QStringLiteral("history") }, { QStringLiteral("contact"), id }, { QStringLiteral("max"), max } },
          [this, id](const QJsonObject &r) {
              QVariantList messages;
              const QJsonArray list = r.value(QStringLiteral("messages")).toArray();
              for (const QJsonValue &v : list) {
                  const QJsonObject m = v.toObject();
                  messages << QVariantMap {
                      { QStringLiteral("msgId"), m.value(QStringLiteral("msg_id")).toString() },
                      { QStringLiteral("my"), m.value(QStringLiteral("outgoing")).toBool() },
                      // O termchatd manda segundos desde 1970.
                      { QStringLiteral("when"), m.value(QStringLiteral("time")).toDouble() * 1000.0 },
                      { QStringLiteral("currentState"), m.value(QStringLiteral("state")).toString() },
                      { QStringLiteral("caption"), m.value(QStringLiteral("text")).toString() },
                  };
              }
              emit historyArrived(id, messages);
          });
}

void Social::markRead(const QString &id)
{
    request({ { QStringLiteral("op"), QStringLiteral("mark_read") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &) { updateFriends(); });
}

// --- Trocar IDs por arquivo ---------------------------------------------------

QString Social::extractId(const QString &caption)
{
    static const QRegularExpression re(QStringLiteral("tc1:[a-z2-7]{56}(\\.onion)?:[a-z2-7]{52}"),
                                       QRegularExpression::CaseInsensitiveOption);
    const auto m = re.match(caption);
    return m.hasMatch() ? m.captured(0) : QString();
}

static QString downloadsFolder()
{
    if (const QString p = qEnvironmentVariable("LBLAUNCH_DOWNLOADS_DIR"); !p.isEmpty())
        return p;
    const QString d = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return d.isEmpty() ? QDir::homePath() : d;
}

QString Social::exportMyId()
{
    if (m_myId.isEmpty())
        return QString();
    QString name = User::instance()->nickname();
    name.replace(QRegularExpression(QStringLiteral("[/\\\\:*?\"<>|]")), QStringLiteral("_"));
    const QString dir = downloadsFolder();
    QDir().mkpath(dir);
    const QString file = dir + QStringLiteral("/ID do Lobby - ") + name + QStringLiteral(".txt");
    QFile f(file);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return QString();
    f.write(QStringLiteral("Para me adicionar como amigo no Lobby (ou no TermChat), use este ID:\n%1\n").arg(m_myId).toUtf8());
    return file;
}

QVariantList Social::idsInDownloads() const
{
    QVariantList list;
    const auto files = QDir(downloadsFolder()).entryInfoList({ QStringLiteral("*.txt") }, QDir::Files, QDir::Time);
    for (const QFileInfo &fi : files) {
        if (fi.size() > 8192)
            continue;
        QFile f(fi.absoluteFilePath());
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QString id = extractId(QString::fromUtf8(f.readAll()));
        if (id.isEmpty() || id.compare(m_myId, Qt::CaseInsensitive) == 0)
            continue;
        QString name = fi.completeBaseName();
        name.remove(QRegularExpression(QStringLiteral("^ID do Lobby - ")));
        list << QVariantMap { { QStringLiteral("file"), fi.fileName() }, { QStringLiteral("name"), name.left(32) },
                               { QStringLiteral("id"), id } };
    }
    return list;
}

QColor Social::friendColor(const QString &id)
{
    static const QList<QColor> colors { QColor(0xE0, 0x68, 0x3A), QColor(0x3A, 0x7B, 0xD5), QColor(0x4C, 0xAF, 0x7D),
                                       QColor(0xB8, 0x3A, 0x3A), QColor(0x8E, 0x5B, 0xC9), QColor(0xD4, 0xA0, 0x24) };
    const QByteArray h = QCryptographicHash::hash(id.toLatin1(), QCryptographicHash::Md5);
    return colors.at(static_cast<uchar>(h.at(0)) % colors.size());
}
