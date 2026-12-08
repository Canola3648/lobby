#include "agentepolkit.h"

#include <QJSEngine>
#include <QLoggingCategory>
#include <PolkitQt1/Subject>

#include <pwd.h>
#include <unistd.h>

Q_LOGGING_CATEGORY(logPolkit, "lblaunch.polkit")

AgentePolkit::AgentePolkit(QObject *parent)
    : PolkitQt1::Agent::Listener(parent)
{
    // Só faz sentido numa sessão de login de verdade (tty ou tela de login).
    if (qEnvironmentVariableIsSet("LBLAUNCH_SEM_POLKIT"))
        return;
    PolkitQt1::UnixSessionSubject sessao(getpid());
    m_registrado = registerListener(sessao, QStringLiteral("/org/lblaunch/AgentePolkit"));
    if (!m_registrado)
        qCWarning(logPolkit) << "não foi possível registrar o agente do polkit (outro agente ativo ou fora de uma sessão de login)";
}

AgentePolkit *AgentePolkit::instancia()
{
    static AgentePolkit *unico = new AgentePolkit(nullptr);
    return unico;
}

AgentePolkit *AgentePolkit::create(QQmlEngine *, QJSEngine *)
{
    auto *a = instancia();
    QJSEngine::setObjectOwnership(a, QJSEngine::CppOwnership);
    return a;
}

int AgentePolkit::escolherIdentidade(const QStringList &usuarios, const QString &eu)
{
    if (usuarios.isEmpty())
        return -1;
    const int proprio = usuarios.indexOf(eu);
    if (proprio >= 0)
        return proprio;
    // Sem o próprio usuário na lista, o root (senha do root) é o mais comum.
    const int root = usuarios.indexOf(QStringLiteral("root"));
    return root >= 0 ? root : 0;
}

QString AgentePolkit::usuario() const
{
    return m_identidade.isValid() ? m_identidade.toString().section(QLatin1Char(':'), 1) : QString();
}

void AgentePolkit::initiateAuthentication(const QString &actionId, const QString &message, const QString &,
                                          const PolkitQt1::Details &, const QString &cookie,
                                          const PolkitQt1::Identity::List &identities, PolkitQt1::Agent::AsyncResult *result)
{
    qCInfo(logPolkit) << "pedido" << actionId;
    if (m_resultado) { // um pedido por vez
        result->setError(QStringLiteral("Outro pedido de senha já está aberto."));
        result->setCompleted();
        return;
    }
    QStringList usuarios;
    PolkitQt1::Identity::List validas;
    for (const auto &id : identities) {
        if (id.toString().startsWith(QLatin1String("unix-user:"))) {
            usuarios << id.toString().section(QLatin1Char(':'), 1);
            validas << id;
        }
    }
    QString eu;
    if (const passwd *pw = getpwuid(getuid()))
        eu = QString::fromLocal8Bit(pw->pw_name);
    const int i = escolherIdentidade(usuarios, eu);
    if (i < 0) {
        result->setError(QStringLiteral("Nenhum usuário pode autorizar este pedido."));
        result->setCompleted();
        return;
    }
    m_identidade = validas[i];
    m_cookie = cookie;
    m_mensagem = message;
    m_resultado = result;
    emit pedidoChanged();
    iniciarSessao();
}

void AgentePolkit::iniciarSessao()
{
    if (m_sessao)
        m_sessao->deleteLater();
    m_aguardando = false;
    m_sessao = new PolkitQt1::Agent::Session(m_identidade, m_cookie, nullptr, this);
    connect(m_sessao, &PolkitQt1::Agent::Session::request, this, [this](const QString &, bool) {
        m_aguardando = true;
        if (!m_senhaPendente.isEmpty()) {
            m_sessao->setResponse(m_senhaPendente);
            m_senhaPendente.clear();
        }
    });
    connect(m_sessao, &PolkitQt1::Agent::Session::showError, this, [](const QString &t) { qCInfo(logPolkit) << "erro:" << t; });
    connect(m_sessao, &PolkitQt1::Agent::Session::completed, this, [this](bool autorizado) {
        m_conferindo = false;
        emit conferindoChanged();
        if (!m_resultado)
            return;
        if (autorizado) {
            m_resultado->setCompleted();
            encerrar();
        } else {
            emit senhaErrada();
            iniciarSessao(); // pede de novo
        }
    });
    m_sessao->initiate();
}

void AgentePolkit::responder(const QString &senha)
{
    if (!m_sessao || m_conferindo)
        return;
    m_conferindo = true;
    emit conferindoChanged();
    if (m_aguardando) {
        m_aguardando = false;
        m_sessao->setResponse(senha);
    } else {
        m_senhaPendente = senha; // o PAM ainda não pediu
    }
}

void AgentePolkit::cancelar()
{
    if (!m_resultado)
        return;
    if (m_sessao)
        m_sessao->cancel();
    m_resultado->setError(QStringLiteral("Cancelado."));
    m_resultado->setCompleted();
    encerrar();
}

bool AgentePolkit::initiateAuthenticationFinish()
{
    return true;
}

void AgentePolkit::cancelAuthentication()
{
    if (m_sessao)
        m_sessao->cancel();
    if (m_resultado)
        m_resultado->setCompleted();
    encerrar();
}

void AgentePolkit::encerrar()
{
    if (m_sessao)
        m_sessao->deleteLater();
    m_sessao = nullptr;
    m_resultado = nullptr;
    m_senhaPendente.clear();
    m_aguardando = false;
    if (m_conferindo) {
        m_conferindo = false;
        emit conferindoChanged();
    }
    emit pedidoChanged();
}
