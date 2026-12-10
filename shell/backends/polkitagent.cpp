#include "polkitagent.h"

#include <QJSEngine>
#include <QLoggingCategory>
#include <PolkitQt1/Subject>

#include <pwd.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(logPolkit, "lblaunch.polkit")

PolkitAgent::PolkitAgent(QObject *parent)
    : PolkitQt1::Agent::Listener(parent)
{
    // Só faz sentido numa sessão de login de verdade (tty ou tela de login).
    if (qEnvironmentVariableIsSet("LBLAUNCH_NO_POLKIT"))
        return;
    PolkitQt1::UnixSessionSubject session(getpid());
    m_registered = registerListener(session, QStringLiteral("/org/lblaunch/PolkitAgent"));
    if (!m_registered)
        qCWarning(logPolkit) << "não foi possível registrar o agente do polkit (outro agente ativo ou fora de uma sessão de login)";
}

PolkitAgent *PolkitAgent::instance()
{
    static PolkitAgent *single = new PolkitAgent(nullptr);
    return single;
}

PolkitAgent *PolkitAgent::create(QQmlEngine *, QJSEngine *)
{
    auto *a = instance();
    QJSEngine::setObjectOwnership(a, QJSEngine::CppOwnership);
    return a;
}

int PolkitAgent::chooseIdentity(const QStringList &users, const QString &self)
{
    if (users.isEmpty())
        return -1;
    const int own = users.indexOf(self);
    if (own >= 0)
        return own;
    // Sem o próprio usuário na lista, o root (senha do root) é o mais comum.
    const int root = users.indexOf(QStringLiteral("root"));
    return root >= 0 ? root : 0;
}

QString PolkitAgent::user() const
{
    return m_identity.isValid() ? m_identity.toString().section(QLatin1Char(':'), 1) : QString();
}

void PolkitAgent::initiateAuthentication(const QString &actionId, const QString &message, const QString &,
                                          const PolkitQt1::Details &, const QString &cookie,
                                          const PolkitQt1::Identity::List &identities, PolkitQt1::Agent::AsyncResult *result)
{
    qCInfo(logPolkit) << "currentRequest" << actionId;
    if (m_result) { // um pedido por vez
        result->setError(QStringLiteral("Outro pedido de senha já está aberto."));
        result->setCompleted();
        return;
    }
    QStringList users;
    PolkitQt1::Identity::List valid;
    for (const auto &id : identities) {
        if (id.toString().startsWith(QLatin1String("unix-user:"))) {
            users << id.toString().section(QLatin1Char(':'), 1);
            valid << id;
        }
    }
    QString self;
    if (const passwd *pw = getpwuid(getuid()))
        self = QString::fromLocal8Bit(pw->pw_name);
    const int i = chooseIdentity(users, self);
    if (i < 0) {
        result->setError(QStringLiteral("Nenhum usuário pode autorizar este pedido."));
        result->setCompleted();
        return;
    }
    m_identity = valid[i];
    m_cookie = cookie;
    m_message = message;
    m_result = result;
    emit currentRequestChanged();
    startSession();
}

void PolkitAgent::startSession()
{
    if (m_session)
        m_session->deleteLater();
    m_waiting = false;
    m_session = new PolkitQt1::Agent::Session(m_identity, m_cookie, nullptr, this);
    connect(m_session, &PolkitQt1::Agent::Session::request, this, [this](const QString &, bool) {
        m_waiting = true;
        if (!m_pendingPassword.isEmpty()) {
            m_session->setResponse(m_pendingPassword);
            m_pendingPassword.clear();
        }
    });
    connect(m_session, &PolkitQt1::Agent::Session::showError, this, [](const QString &t) { qCInfo(logPolkit) << "erro:" << t; });
    connect(m_session, &PolkitQt1::Agent::Session::completed, this, [this](bool authorized) {
        m_checking = false;
        emit checkingChanged();
        if (!m_result)
            return;
        if (authorized) {
            m_result->setCompleted();
            end();
        } else {
            emit wrongPassword();
            startSession(); // pede de novo
        }
    });
    m_session->initiate();
}

void PolkitAgent::reply(const QString &password)
{
    if (!m_session || m_checking)
        return;
    m_checking = true;
    emit checkingChanged();
    if (m_waiting) {
        m_waiting = false;
        m_session->setResponse(password);
    } else {
        m_pendingPassword = password; // o PAM ainda não pediu
    }
}

void PolkitAgent::cancel()
{
    if (!m_result)
        return;
    if (m_session)
        m_session->cancel();
    m_result->setError(QStringLiteral("Cancelled."));
    m_result->setCompleted();
    end();
}

bool PolkitAgent::initiateAuthenticationFinish()
{
    return true;
}

void PolkitAgent::cancelAuthentication()
{
    if (m_session)
        m_session->cancel();
    if (m_result)
        m_result->setCompleted();
    end();
}

void PolkitAgent::end()
{
    if (m_session)
        m_session->deleteLater();
    m_session = nullptr;
    m_result = nullptr;
    m_pendingPassword.clear();
    m_waiting = false;
    if (m_checking) {
        m_checking = false;
        emit checkingChanged();
    }
    emit currentRequestChanged();
}
