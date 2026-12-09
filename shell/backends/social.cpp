#include "social.h"
#include "usuario.h"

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

namespace {
// Um cofre por usuário do Linux (fica em ~/.termchat/lobby).
const QString perfilDoCofre = QStringLiteral("lobby");
}

Social::Social(QObject *parent, const QString &socket)
    : QObject(parent)
    , m_caminho(socket.isEmpty() ? caminhoDoSocket() : socket)
{
    connect(&m_socket, &QLocalSocket::connected, this, &Social::conectou);
    connect(&m_socket, &QLocalSocket::disconnected, this, &Social::desconectou);
    connect(&m_socket, &QLocalSocket::readyRead, this, &Social::lerLinhas);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState)
            desconectou();
    });
    // Sem o termchatd (não instalado, ainda subindo ou reiniciando): tenta de novo.
    m_reconectar.setSingleShot(true);
    m_reconectar.setInterval(3000);
    connect(&m_reconectar, &QTimer::timeout, this, [this] {
        if (m_socket.state() == QLocalSocket::UnconnectedState)
            m_socket.connectToServer(m_caminho);
    });
    // O apelido do Lobby é o nome que os amigos veem.
    connect(Usuario::instancia(), &Usuario::perfilChanged, this, [this] {
        if (m_estado != QLatin1String("semServico") && m_estado != QLatin1String("trancado"))
            pedir({ { QStringLiteral("op"), QStringLiteral("set_setting") },
                    { QStringLiteral("key"), QStringLiteral("apelido") },
                    { QStringLiteral("value"), Usuario::instancia()->apelido() } });
    });
    if (qEnvironmentVariableIntValue("LBLAUNCH_SEM_SOCIAL") == 0)
        m_socket.connectToServer(m_caminho);
}

Social::~Social()
{
    // O socket fecha depois dos outros membros: nada de slots no meio da destruição.
    m_socket.disconnect(this);
    m_esperando.clear();
}

Social *Social::instancia()
{
    static Social *unico = new Social(nullptr);
    return unico;
}

Social *Social::create(QQmlEngine *, QJSEngine *)
{
    auto *s = instancia();
    QJSEngine::setObjectOwnership(s, QJSEngine::CppOwnership);
    return s;
}

QString Social::caminhoDoSocket()
{
    if (const QString p = qEnvironmentVariable("LBLAUNCH_TERMCHAT_SOCKET"); !p.isEmpty())
        return p;
    const QString rt = qEnvironmentVariable("XDG_RUNTIME_DIR");
    return rt.isEmpty() ? QStringLiteral("/tmp/termchat-%1/termchatd.sock").arg(getuid())
                        : rt + QStringLiteral("/termchat/termchatd.sock");
}

QString Social::idCurto(const QString &chaveHex)
{
    const QByteArray chave = QByteArray::fromHex(chaveHex.toLatin1());
    if (chave.isEmpty())
        return QString();
    const QByteArray h = QCryptographicHash::hash(QByteArrayLiteral("Lobby-ID-v1") + chave, QCryptographicHash::Sha256);
    const quint64 n = qFromBigEndian<quint64>(h.constData()) % 1000000000000ULL;
    const QString d = QStringLiteral("%1").arg(n, 12, 10, QLatin1Char('0'));
    return QStringLiteral("LB-%1-%2-%3").arg(d.mid(0, 4), d.mid(4, 4), d.mid(8, 4));
}

QString Social::senhaDoCofre(const QString &senha)
{
    // O TermChat pede no mínimo 8 caracteres; senhas do Linux podem ser menores.
    return senha.toUtf8().size() >= 8 ? senha : QStringLiteral("lobby:") + senha;
}

QString Social::textoEstado() const
{
    if (m_estado == QLatin1String("semServico")) return QStringLiteral("Serviço online indisponível");
    if (m_estado == QLatin1String("trancado")) return QStringLiteral("Desconectado");
    if (m_estado == QLatin1String("conectando")) return QStringLiteral("Conectando (%1%)").arg(m_progresso);
    if (m_estado == QLatin1String("online")) return QStringLiteral("Online");
    if (m_estado == QLatin1String("erro")) return QStringLiteral("Erro na conexão");
    return QStringLiteral("Offline");
}

int Social::naoLidas() const
{
    int n = 0;
    for (const QVariant &a : m_amigos)
        n += a.toMap().value(QStringLiteral("naoLidas")).toInt();
    return n;
}

void Social::setEstado(const QString &estado, int progresso)
{
    if (estado == m_estado && progresso == m_progresso)
        return;
    m_estado = estado;
    m_progresso = progresso;
    emit estadoChanged();
}

void Social::setAbrindo(bool a)
{
    if (a == m_abrindo)
        return;
    m_abrindo = a;
    emit abrindoChanged();
}

// --- Socket ------------------------------------------------------------------

void Social::pedir(QJsonObject pedido, Resposta resposta)
{
    if (m_socket.state() != QLocalSocket::ConnectedState) {
        if (resposta)
            resposta({ { QStringLiteral("ok"), false }, { QStringLiteral("error"), QStringLiteral("io") },
                       { QStringLiteral("message"), QStringLiteral("O Serviço online não está rodando.") } });
        return;
    }
    const int id = m_proximoId++;
    pedido.insert(QStringLiteral("id"), id);
    if (resposta)
        m_esperando.insert(id, std::move(resposta));
    m_socket.write(QJsonDocument(pedido).toJson(QJsonDocument::Compact) + '\n');
}

void Social::conectou()
{
    m_buffer.clear();
    pedir({ { QStringLiteral("op"), QStringLiteral("check") }, { QStringLiteral("profile"), perfilDoCofre } },
          [this](const QJsonObject &r) {
              m_cofreExiste = r.value(QStringLiteral("vault_exists")).toBool();
              emit estadoChanged();
          });
    pedir({ { QStringLiteral("op"), QStringLiteral("status") } }, [this](const QJsonObject &r) {
        atualizarEstado(r);
        if (m_estado != QLatin1String("trancado"))
            atualizarAmigos();
    });
}

void Social::desconectou()
{
    // Respostas que não vão chegar.
    const auto pendentes = std::exchange(m_esperando, {});
    for (const Resposta &r : pendentes)
        r({ { QStringLiteral("ok"), false }, { QStringLiteral("error"), QStringLiteral("io") },
            { QStringLiteral("message"), QStringLiteral("O Serviço online parou.") } });
    setAbrindo(false);
    setEstado(QStringLiteral("semServico"));
    m_meuId.clear();
    m_minhaChave.clear();
    if (!m_amigos.isEmpty() || !m_pedidos.isEmpty()) {
        m_amigos.clear();
        m_pedidos.clear();
        emit amigosChanged();
    }
    m_reconectar.start();
}

void Social::lerLinhas()
{
    m_buffer += m_socket.readAll();
    int fim;
    while ((fim = m_buffer.indexOf('\n')) >= 0) {
        const QByteArray linha = m_buffer.left(fim);
        m_buffer.remove(0, fim + 1);
        const QJsonObject obj = QJsonDocument::fromJson(linha).object();
        if (obj.isEmpty())
            continue;
        if (obj.contains(QStringLiteral("ev"))) {
            evento(obj);
        } else if (const auto r = m_esperando.take(obj.value(QStringLiteral("id")).toInt())) {
            r(obj);
        }
    }
}

// --- Estado e amigos ------------------------------------------------------------

void Social::atualizarEstado(const QJsonObject &obj)
{
    const QString s = obj.value(QStringLiteral("state")).toString();
    QString estado = QStringLiteral("offline");
    if (s == QLatin1String("locked")) estado = QStringLiteral("trancado");
    else if (s == QLatin1String("starting") || s == QLatin1String("bootstrap")) estado = QStringLiteral("conectando");
    else if (s == QLatin1String("online")) estado = QStringLiteral("online");
    else if (s == QLatin1String("error")) estado = QStringLiteral("erro");
    if (obj.contains(QStringLiteral("my_id")))
        m_meuId = obj.value(QStringLiteral("my_id")).toString();
    if (estado == QLatin1String("trancado"))
        m_meuId.clear();
    lembrarChave(obj.value(QStringLiteral("contact_id")).toString());
    setEstado(estado, obj.value(QStringLiteral("progress")).toInt());
    emit estadoChanged(); // meuId pode ter mudado sozinho
}

void Social::lembrarChave(const QString &chaveHex)
{
    if (!chaveHex.isEmpty())
        m_minhaChave = chaveHex;
    const QString id = idCurto(chaveHex);
    if (!id.isEmpty())
        Usuario::instancia()->definirIdDaChave(id);
}

void Social::atualizarAmigos()
{
    pedir({ { QStringLiteral("op"), QStringLiteral("friends") } }, [this](const QJsonObject &r) {
        if (!r.value(QStringLiteral("ok")).toBool())
            return;
        QVariantList amigos, pedidos;
        const QJsonArray lista = r.value(QStringLiteral("friends")).toArray();
        for (const QJsonValue &v : lista) {
            const QJsonObject f = v.toObject();
            const QString estado = f.value(QStringLiteral("state")).toString();
            const QVariantMap a {
                { QStringLiteral("id"), f.value(QStringLiteral("id")).toString() },
                { QStringLiteral("nome"), f.value(QStringLiteral("nick")).toString() },
                { QStringLiteral("tcId"), f.value(QStringLiteral("tc_id")).toString() },
                { QStringLiteral("estado"), estado },
                { QStringLiteral("online"), f.value(QStringLiteral("online")).toBool() },
                { QStringLiteral("naoLidas"), f.value(QStringLiteral("unread")).toInt() },
                { QStringLiteral("naFila"), f.value(QStringLiteral("queued")).toInt() },
            };
            if (estado == QLatin1String("accepted"))
                amigos << a;
            else if (estado == QLatin1String("pending_in") || estado == QLatin1String("pending_out"))
                pedidos << a;
        }
        // Online primeiro, depois por nome.
        std::stable_sort(amigos.begin(), amigos.end(), [](const QVariant &a, const QVariant &b) {
            const QVariantMap x = a.toMap(), y = b.toMap();
            if (x.value(QStringLiteral("online")).toBool() != y.value(QStringLiteral("online")).toBool())
                return x.value(QStringLiteral("online")).toBool();
            return x.value(QStringLiteral("nome")).toString().localeAwareCompare(y.value(QStringLiteral("nome")).toString()) < 0;
        });
        if (amigos != m_amigos || pedidos != m_pedidos) {
            m_amigos = amigos;
            m_pedidos = pedidos;
            emit amigosChanged();
        }
    });
}

QVariantMap Social::amigo(const QString &id) const
{
    for (const QVariantList *l : { &m_amigos, &m_pedidos })
        for (const QVariant &v : *l)
            if (v.toMap().value(QStringLiteral("id")).toString() == id)
                return v.toMap();
    return {};
}

void Social::evento(const QJsonObject &ev)
{
    const QString tipo = ev.value(QStringLiteral("ev")).toString();
    const QString id = ev.value(QStringLiteral("id")).toString();
    if (tipo == QLatin1String("net")) {
        atualizarEstado(ev);
        return;
    }
    if (tipo == QLatin1String("message")) {
        const QString nome = amigo(id).value(QStringLiteral("nome")).toString();
        emit mensagemRecebida(id, nome, ev.value(QStringLiteral("text")).toString());
    } else if (tipo == QLatin1String("message_state")) {
        emit mensagemMudou(id, ev.value(QStringLiteral("msg_id")).toString(), ev.value(QStringLiteral("state")).toString());
    } else if (tipo == QLatin1String("friend_request")) {
        const QString nome = ev.value(QStringLiteral("friend")).toObject().value(QStringLiteral("nick")).toString();
        emit pedidoRecebido(id, nome);
    } else if (tipo == QLatin1String("friend_online")) {
        emit amigoOnline(id, amigo(id).value(QStringLiteral("nome")).toString());
    }
    if (tipo != QLatin1String("log"))
        atualizarAmigos();
}

void Social::erroDoPedido(const QJsonObject &resp)
{
    QString msg = resp.value(QStringLiteral("message")).toString();
    if (msg.isEmpty())
        msg = QStringLiteral("Não foi possível concluir (%1).").arg(resp.value(QStringLiteral("error")).toString());
    emit falhou(msg);
}

// --- Ações -----------------------------------------------------------------------

QString Social::arquivoDaChave()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/lblaunch/online/chave-do-cofre");
}

QString Social::chaveDoCofre(bool criar)
{
    QFile f(arquivoDaChave());
    if (f.open(QIODevice::ReadOnly)) {
        const QString chave = QString::fromLatin1(f.readAll()).trimmed();
        if (chave.size() >= 32)
            return chave;
    }
    if (!criar)
        return {};
    // 32 bytes do gerador do sistema (getrandom), em base64 sem '=': 43 caracteres.
    QByteArray bytes(32, Qt::Uninitialized);
    QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(bytes.data()), bytes.size() / 4);
    const QString chave = QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
    const QFileInfo info(f.fileName());
    QDir().mkpath(info.absolutePath());
    QFile::setPermissions(info.absolutePath(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    QSaveFile s(f.fileName());
    // Permissão antes de escrever: a chave nunca fica legível por outros.
    if (!s.open(QIODevice::WriteOnly) || !s.setPermissions(QFile::ReadOwner | QFile::WriteOwner)
        || s.write(chave.toLatin1() + '\n') < 0 || !s.commit()) {
        qWarning() << "Serviço online: não foi possível gravar" << f.fileName();
        return {};
    }
    return chave;
}

void Social::conectar()
{
    if (m_abrindo || m_estado != QLatin1String("trancado"))
        return;
    if (!m_cofreExiste) {
        const QString chave = chaveDoCofre(true);
        if (chave.isEmpty())
            emit falhou(QStringLiteral("Não foi possível criar a chave do Serviço online."));
        else
            abrirCofre(chave);
        return;
    }
    const QString chave = chaveDoCofre(false);
    if (chave.isEmpty())
        emit precisaSenhaAntiga(); // cofre criado com a senha do Linux
    else
        abrirCofre(chave);
}

void Social::abrirCofre(const QString &chave)
{
    setAbrindo(true);
    // Abrir o cofre leva cerca de 1 s (Argon2id); o termchatd responde depois.
    pedir({ { QStringLiteral("op"), m_cofreExiste ? QStringLiteral("unlock") : QStringLiteral("create") },
            { QStringLiteral("profile"), perfilDoCofre },
            { QStringLiteral("password"), chave },
            { QStringLiteral("nick"), Usuario::instancia()->apelido() } },
          [this](const QJsonObject &r) {
              setAbrindo(false);
              if (!r.value(QStringLiteral("ok")).toBool()) {
                  if (r.value(QStringLiteral("error")).toString() == QLatin1String("password"))
                      emit precisaSenhaAntiga(); // o cofre abre com outra senha
                  else
                      erroDoPedido(r);
                  return;
              }
              m_cofreExiste = true;
              depoisDeAbrir(r);
          });
}

void Social::depoisDeAbrir(const QJsonObject &r)
{
    lembrarChave(r.value(QStringLiteral("contact_id")).toString());
    m_meuId = r.value(QStringLiteral("my_id")).toString();
    m_portaDireta = r.value(QStringLiteral("direct_port")).toInt();
    if (m_estado == QLatin1String("trancado"))
        setEstado(QStringLiteral("conectando"));
    emit estadoChanged();
    if (r.contains(QStringLiteral("net_error"))) {
        setEstado(QStringLiteral("erro"));
        emit falhou(r.value(QStringLiteral("net_message")).toString());
    }
    atualizarAmigos();
    emit entrou();
}

void Social::entrarComSenhaAntiga(const QString &antiga)
{
    if (m_abrindo)
        return;
    setAbrindo(true);
    // Senha digitada como está ou com o ajuste de 8 caracteres do Lobby.
    const QString senha = senhaDoCofre(antiga);
    pedir({ { QStringLiteral("op"), QStringLiteral("unlock") }, { QStringLiteral("profile"), perfilDoCofre },
            { QStringLiteral("password"), senha } },
          [this, senha](const QJsonObject &r) {
              if (!r.value(QStringLiteral("ok")).toBool()) {
                  setAbrindo(false);
                  if (r.value(QStringLiteral("error")).toString() == QLatin1String("password"))
                      emit senhaErrada(QStringLiteral("A senha não confere. Tente de novo."));
                  else
                      erroDoPedido(r);
                  return;
              }
              // Cofre aberto: dali em diante abre sozinho, com a chave.
              const QString chave = chaveDoCofre(true);
              auto fim = [this, r](const QJsonObject &t) {
                  setAbrindo(false);
                  if (!t.isEmpty() && !t.value(QStringLiteral("ok")).toBool())
                      erroDoPedido(t);
                  depoisDeAbrir(r);
              };
              if (chave.isEmpty()) {
                  fim({});
                  return;
              }
              pedir({ { QStringLiteral("op"), QStringLiteral("change_password") },
                      { QStringLiteral("old"), senha }, { QStringLiteral("new"), chave } }, fim);
          });
}

void Social::sair()
{
    pedir({ { QStringLiteral("op"), QStringLiteral("lock") } });
}

void Social::adicionar(const QString &tcId, const QString &nome, const QString &recado)
{
    const QString n = nome.trimmed().isEmpty() ? QStringLiteral("Amigo") : nome.trimmed();
    QJsonObject p { { QStringLiteral("op"), QStringLiteral("add") }, { QStringLiteral("tc_id"), tcId.trimmed() },
                    { QStringLiteral("nick"), n } };
    if (!recado.isEmpty())
        p.insert(QStringLiteral("note"), recado);
    pedir(p, [this](const QJsonObject &r) {
        if (!r.value(QStringLiteral("ok")).toBool())
            erroDoPedido(r);
        atualizarAmigos();
    });
}

void Social::aceitar(const QString &id)
{
    pedir({ { QStringLiteral("op"), QStringLiteral("accept") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &r) { if (!r.value(QStringLiteral("ok")).toBool()) erroDoPedido(r); atualizarAmigos(); });
}

void Social::recusar(const QString &id)
{
    pedir({ { QStringLiteral("op"), QStringLiteral("reject") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &r) { if (!r.value(QStringLiteral("ok")).toBool()) erroDoPedido(r); atualizarAmigos(); });
}

void Social::remover(const QString &id)
{
    pedir({ { QStringLiteral("op"), QStringLiteral("remove") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &r) { if (!r.value(QStringLiteral("ok")).toBool()) erroDoPedido(r); atualizarAmigos(); });
}

void Social::enviar(const QString &id, const QString &texto)
{
    const QString t = texto.trimmed();
    if (t.isEmpty())
        return;
    pedir({ { QStringLiteral("op"), QStringLiteral("send") }, { QStringLiteral("contact"), id }, { QStringLiteral("text"), t } },
          [this, id](const QJsonObject &r) {
              if (!r.value(QStringLiteral("ok")).toBool())
                  erroDoPedido(r);
              pedirHistorico(id);
          });
}

void Social::pedirHistorico(const QString &id, int maximo)
{
    pedir({ { QStringLiteral("op"), QStringLiteral("history") }, { QStringLiteral("contact"), id }, { QStringLiteral("max"), maximo } },
          [this, id](const QJsonObject &r) {
              QVariantList mensagens;
              const QJsonArray lista = r.value(QStringLiteral("messages")).toArray();
              for (const QJsonValue &v : lista) {
                  const QJsonObject m = v.toObject();
                  mensagens << QVariantMap {
                      { QStringLiteral("msgId"), m.value(QStringLiteral("msg_id")).toString() },
                      { QStringLiteral("minha"), m.value(QStringLiteral("outgoing")).toBool() },
                      // O termchatd manda segundos desde 1970.
                      { QStringLiteral("quando"), m.value(QStringLiteral("time")).toDouble() * 1000.0 },
                      { QStringLiteral("estado"), m.value(QStringLiteral("state")).toString() },
                      { QStringLiteral("texto"), m.value(QStringLiteral("text")).toString() },
                  };
              }
              emit historicoChegou(id, mensagens);
          });
}

void Social::marcarLido(const QString &id)
{
    pedir({ { QStringLiteral("op"), QStringLiteral("mark_read") }, { QStringLiteral("contact"), id } },
          [this](const QJsonObject &) { atualizarAmigos(); });
}

// --- Trocar IDs por arquivo ---------------------------------------------------

QString Social::extrairId(const QString &texto)
{
    static const QRegularExpression re(QStringLiteral("tc1:[a-z2-7]{56}(\\.onion)?:[a-z2-7]{52}"),
                                       QRegularExpression::CaseInsensitiveOption);
    const auto m = re.match(texto);
    return m.hasMatch() ? m.captured(0) : QString();
}

static QString pastaDownloads()
{
    if (const QString p = qEnvironmentVariable("LBLAUNCH_PASTA_DOWNLOADS"); !p.isEmpty())
        return p;
    const QString d = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    return d.isEmpty() ? QDir::homePath() : d;
}

QString Social::exportarMeuId()
{
    if (m_meuId.isEmpty())
        return QString();
    QString nome = Usuario::instancia()->apelido();
    nome.replace(QRegularExpression(QStringLiteral("[/\\\\:*?\"<>|]")), QStringLiteral("_"));
    const QString dir = pastaDownloads();
    QDir().mkpath(dir);
    const QString arquivo = dir + QStringLiteral("/ID do Lobby - ") + nome + QStringLiteral(".txt");
    QFile f(arquivo);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text))
        return QString();
    f.write(QStringLiteral("Para me adicionar como amigo no Lobby (ou no TermChat), use este ID:\n%1\n").arg(m_meuId).toUtf8());
    return arquivo;
}

QVariantList Social::idsNosDownloads() const
{
    QVariantList lista;
    const auto arquivos = QDir(pastaDownloads()).entryInfoList({ QStringLiteral("*.txt") }, QDir::Files, QDir::Time);
    for (const QFileInfo &fi : arquivos) {
        if (fi.size() > 8192)
            continue;
        QFile f(fi.absoluteFilePath());
        if (!f.open(QIODevice::ReadOnly))
            continue;
        const QString id = extrairId(QString::fromUtf8(f.readAll()));
        if (id.isEmpty() || id.compare(m_meuId, Qt::CaseInsensitive) == 0)
            continue;
        QString nome = fi.completeBaseName();
        nome.remove(QRegularExpression(QStringLiteral("^ID do Lobby - ")));
        lista << QVariantMap { { QStringLiteral("arquivo"), fi.fileName() }, { QStringLiteral("nome"), nome.left(32) },
                               { QStringLiteral("id"), id } };
    }
    return lista;
}

QColor Social::corDoAmigo(const QString &id)
{
    static const QList<QColor> cores { QColor(0xE0, 0x68, 0x3A), QColor(0x3A, 0x7B, 0xD5), QColor(0x4C, 0xAF, 0x7D),
                                       QColor(0xB8, 0x3A, 0x3A), QColor(0x8E, 0x5B, 0xC9), QColor(0xD4, 0xA0, 0x24) };
    const QByteArray h = QCryptographicHash::hash(id.toLatin1(), QCryptographicHash::Md5);
    return cores.at(static_cast<uchar>(h.at(0)) % cores.size());
}
