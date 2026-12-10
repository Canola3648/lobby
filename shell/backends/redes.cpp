#include "redes.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusReply>
#include <QDBusVariant>
#include <QJSEngine>
#include <QSet>
#include <QTimer>

#include <algorithm>

using ConfigNM = QMap<QString, QVariantMap>;
Q_DECLARE_METATYPE(ConfigNM)

namespace {
const QString servico = QStringLiteral("org.freedesktop.NetworkManager");
const QString raiz = QStringLiteral("/org/freedesktop/NetworkManager");
const QString ifaceDisp = servico + QStringLiteral(".Device");
const QString ifaceWifi = servico + QStringLiteral(".Device.Wireless");
const QString ifaceAp = servico + QStringLiteral(".AccessPoint");
const QString ifaceAtiva = servico + QStringLiteral(".Connection.Active");
const QString caminhoConfig = raiz + QStringLiteral("/Settings");
const QString ifaceConfig = servico + QStringLiteral(".Settings");
const QString ifaceConexao = servico + QStringLiteral(".Settings.Connection");

QDBusConnection barramento() { return QDBusConnection::systemBus(); }

bool nmRodando()
{
    auto *i = barramento().interface();
    return i && i->isServiceRegistered(servico).value();
}

// Chamadas montadas à mão (sem QDBusInterface, que faz introspecção
// bloqueante) e com timeout curto, para nunca travar a interface.
QDBusMessage mensagem(const QString &caminho, const QString &iface, const QString &metodo, const QVariantList &args = {})
{
    auto m = QDBusMessage::createMethodCall(servico, caminho, iface, metodo);
    m.setArguments(args);
    return m;
}

QDBusMessage chamar(const QString &caminho, const QString &iface, const QString &metodo, const QVariantList &args = {})
{
    return barramento().call(mensagem(caminho, iface, metodo, args), QDBus::Block, 2000);
}

QVariant prop(const QString &caminho, const QString &iface, const QString &nome)
{
    QDBusReply<QVariant> r = chamar(caminho, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"), { iface, nome });
    return r.isValid() ? r.value() : QVariant();
}

void definirProp(const QString &caminho, const QString &iface, const QString &nome, const QVariant &valor)
{
    chamar(caminho, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Set"), { iface, nome, QVariant::fromValue(QDBusVariant(valor)) });
}

QList<QDBusObjectPath> caminhos(const QString &caminho, const QString &iface, const QString &metodo)
{
    QDBusReply<QList<QDBusObjectPath>> r = chamar(caminho, iface, metodo);
    return r.isValid() ? r.value() : QList<QDBusObjectPath>();
}

ConfigNM configuracao(const QString &conexao)
{
    QDBusReply<ConfigNM> r = chamar(conexao, ifaceConexao, QStringLiteral("GetSettings"));
    return r.isValid() ? r.value() : ConfigNM();
}

// Motivos de falha mais comuns (NMActiveConnectionStateReason).
QString motivoEmTexto(uint motivo)
{
    switch (motivo) {
    case 9: // NO_SECRETS
        return QStringLiteral("Senha incorreta ou não informada.");
    case 5: // CONNECT_TIMEOUT
    case 6: // SERVICE_START_TIMEOUT
        return QStringLiteral("A rede demorou demais para responder.");
    case 10: // LOGIN_FAILED
        return QStringLiteral("A rede recusou o acesso.");
    default:
        return QStringLiteral("Não foi possível conectar à rede.");
    }
}
} // namespace

Redes::Redes(QObject *parent)
    : QObject(parent)
{
    qDBusRegisterMetaType<ConfigNM>();
    barramento().connect(servico, raiz, servico, QStringLiteral("StateChanged"), this, SLOT(atualizar()));
    atualizar();
    auto *t = new QTimer(this);
    t->setInterval(15000);
    connect(t, &QTimer::timeout, this, &Redes::atualizar);
    t->start();
}

Redes *Redes::instancia()
{
    static Redes *unica = new Redes(nullptr);
    return unica;
}

Redes *Redes::create(QQmlEngine *, QJSEngine *)
{
    auto *r = instancia();
    QJSEngine::setObjectOwnership(r, QJSEngine::CppOwnership);
    return r;
}

QString Redes::descreverSeguranca(uint flags, uint wpa, uint rsn, bool *suportada)
{
    // NM80211ApSecurityFlags: PSK 0x100, 802.1X 0x200, SAE 0x400, OWE 0x800.
    bool ok = true;
    QString texto;
    if (rsn & 0x400)
        texto = QStringLiteral("WPA3-SAE");
    else if (rsn & 0x100)
        texto = QStringLiteral("WPA2-PSK");
    else if (wpa & 0x100)
        texto = QStringLiteral("WPA-PSK");
    else if ((rsn | wpa) & 0x200) {
        texto = QStringLiteral("WPA2-Enterprise");
        ok = false; // pede usuário e certificado: fora do Lobby por enquanto
    } else if (rsn & 0x800)
        texto = QStringLiteral("OWE");
    else if (flags & 0x1)
        texto = QStringLiteral("WEP");
    else
        texto = QStringLiteral("Aberta");
    if (suportada)
        *suportada = ok;
    return texto;
}

QString Redes::banda(uint mhz)
{
    if (mhz >= 5925) return QStringLiteral("6 GHz");
    if (mhz >= 4900) return QStringLiteral("5 GHz");
    if (mhz >= 2400) return QStringLiteral("2,4 GHz");
    return {};
}

int Redes::canal(uint mhz)
{
    if (mhz == 2484) return 14;
    if (mhz >= 2412 && mhz < 2484) return int(mhz - 2407) / 5;
    if (mhz >= 5925) return int(mhz - 5950) / 5;
    if (mhz >= 4900) return int(mhz - 5000) / 5;
    return 0;
}

QString Redes::caminhoSalvo(const QString &ssid) const
{
    for (const auto &c : caminhos(caminhoConfig, ifaceConfig, QStringLiteral("ListConnections"))) {
        const ConfigNM cfg = configuracao(c.path());
        if (cfg.value(QStringLiteral("connection")).value(QStringLiteral("type")).toString() == QLatin1String("802-11-wireless")
            && cfg.value(QStringLiteral("802-11-wireless")).value(QStringLiteral("ssid")).toByteArray() == ssid.toUtf8())
            return c.path();
    }
    return {};
}

void Redes::atualizar()
{
    QString dispositivo;
    const QList<QDBusObjectPath> dispositivos = nmRodando() ? caminhos(raiz, servico, QStringLiteral("GetDevices")) : QList<QDBusObjectPath>();
    for (const auto &d : dispositivos) {
        if (prop(d.path(), ifaceDisp, QStringLiteral("DeviceType")).toUInt() == 2) {
            dispositivo = d.path();
            break;
        }
    }
    m_dispositivo = dispositivo;
    m_wifiLigado = dispositivo.isEmpty() ? false : prop(raiz, servico, QStringLiteral("WirelessEnabled")).toBool();

    QVariantList lista, registradas;
    QVariantMap detalhes;
    QString seguranca;
    if (!dispositivo.isEmpty()) {
        // Redes salvas, pelo nome (e se têm senha).
        QSet<QByteArray> salvas;
        QList<QPair<QByteArray, bool>> salvasEmOrdem;
        for (const auto &c : caminhos(caminhoConfig, ifaceConfig, QStringLiteral("ListConnections"))) {
            const ConfigNM cfg = configuracao(c.path());
            if (cfg.value(QStringLiteral("connection")).value(QStringLiteral("type")).toString() != QLatin1String("802-11-wireless"))
                continue;
            const QByteArray ssid = cfg.value(QStringLiteral("802-11-wireless")).value(QStringLiteral("ssid")).toByteArray();
            if (ssid.isEmpty() || salvas.contains(ssid))
                continue;
            salvas.insert(ssid);
            salvasEmOrdem.append({ ssid, cfg.contains(QStringLiteral("802-11-wireless-security")) });
        }
        const QString ativo = prop(dispositivo, ifaceWifi, QStringLiteral("ActiveAccessPoint")).value<QDBusObjectPath>().path();
        QHash<QString, QVariantMap> porNome; // um item por nome, o de sinal mais forte
        for (const auto &ap : caminhos(dispositivo, ifaceWifi, QStringLiteral("GetAllAccessPoints"))) {
            const QByteArray ssidBruto = prop(ap.path(), ifaceAp, QStringLiteral("Ssid")).toByteArray();
            const QString ssid = QString::fromUtf8(ssidBruto);
            if (ssid.isEmpty())
                continue; // rede oculta
            const int sinal = prop(ap.path(), ifaceAp, QStringLiteral("Strength")).toInt();
            const bool conectada = ap.path() == ativo;
            if (porNome.contains(ssid) && !conectada && porNome[ssid].value(QStringLiteral("sinal")).toInt() >= sinal)
                continue;
            bool suportada = true;
            const QString seg = descreverSeguranca(prop(ap.path(), ifaceAp, QStringLiteral("Flags")).toUInt(),
                                                   prop(ap.path(), ifaceAp, QStringLiteral("WpaFlags")).toUInt(),
                                                   prop(ap.path(), ifaceAp, QStringLiteral("RsnFlags")).toUInt(), &suportada);
            if (conectada) {
                seguranca = seg;
                const uint mhz = prop(ap.path(), ifaceAp, QStringLiteral("Frequency")).toUInt();
                detalhes = { { QStringLiteral("banda"), banda(mhz) }, { QStringLiteral("canal"), canal(mhz) },
                             { QStringLiteral("sinal"), sinal } };
            }
            porNome[ssid] = { { QStringLiteral("ssid"), ssid },
                              { QStringLiteral("sinal"), sinal },
                              { QStringLiteral("seguranca"), seg },
                              { QStringLiteral("protegida"), seg != QLatin1String("Aberta") },
                              { QStringLiteral("conectada"), conectada || porNome.value(ssid).value(QStringLiteral("conectada")).toBool() },
                              { QStringLiteral("salva"), salvas.contains(ssidBruto) },
                              { QStringLiteral("suportada"), suportada } };
        }
        QList<QVariantMap> ordenadas = porNome.values();
        // Conectada primeiro, depois salvas, depois pelo sinal.
        std::sort(ordenadas.begin(), ordenadas.end(), [](const QVariantMap &a, const QVariantMap &b) {
            const auto chave = [](const QVariantMap &m) {
                return std::make_tuple(!m.value(QStringLiteral("conectada")).toBool(), !m.value(QStringLiteral("salva")).toBool(),
                                       -m.value(QStringLiteral("sinal")).toInt());
            };
            return chave(a) < chave(b);
        });
        for (const auto &m : ordenadas) {
            lista.append(m);
            if (m.value(QStringLiteral("salva")).toBool()) {
                QVariantMap r = m;
                r[QStringLiteral("emAlcance")] = true;
                registradas.append(r);
            }
        }
        // Salvas fora do alcance, depois das que estão perto.
        for (const auto &[ssidBruto, protegida] : std::as_const(salvasEmOrdem)) {
            const QString ssid = QString::fromUtf8(ssidBruto);
            if (porNome.contains(ssid))
                continue;
            registradas.append(QVariantMap { { QStringLiteral("ssid"), ssid },
                                             { QStringLiteral("sinal"), 0 },
                                             { QStringLiteral("seguranca"), protegida ? QStringLiteral("WPA2-PSK") : QStringLiteral("Aberta") },
                                             { QStringLiteral("protegida"), protegida },
                                             { QStringLiteral("conectada"), false },
                                             { QStringLiteral("salva"), true },
                                             { QStringLiteral("suportada"), true },
                                             { QStringLiteral("emAlcance"), false } });
        }
    }
    m_redes = lista;
    m_registradas = registradas;
    m_detalhesWifi = detalhes;
    m_segurancaAtual = seguranca;
    emit mudou();
}

void Redes::procurar()
{
    if (m_dispositivo.isEmpty())
        return;
    barramento().asyncCall(mensagem(m_dispositivo, ifaceWifi, QStringLiteral("RequestScan"), { QVariantMap() }));
    // A lista nova chega alguns segundos depois.
    QTimer::singleShot(4000, this, &Redes::atualizar);
}

void Redes::ligarWifi(bool ligado)
{
    definirProp(raiz, servico, QStringLiteral("WirelessEnabled"), ligado);
    definirProp(raiz, servico, QStringLiteral("WwanEnabled"), ligado);
    QTimer::singleShot(500, this, &Redes::atualizar);
}

void Redes::conectar(const QString &ssid, const QString &senha)
{
    if (m_dispositivo.isEmpty() || m_conectando)
        return;
    const QString salvo = caminhoSalvo(ssid);
    QDBusPendingCall chamada = QDBusPendingCall::fromCompletedCall(QDBusMessage());
    if (!salvo.isEmpty() && senha.isEmpty()) {
        chamada = barramento().asyncCall(mensagem(raiz, servico, QStringLiteral("ActivateConnection"),
                                                  { QVariant::fromValue(QDBusObjectPath(salvo)), QVariant::fromValue(QDBusObjectPath(m_dispositivo)),
                                                    QVariant::fromValue(QDBusObjectPath(QStringLiteral("/"))) }), 30000);
    } else {
        if (!salvo.isEmpty()) { // senha nova para uma rede salva: recria
            chamar(salvo, ifaceConexao, QStringLiteral("Delete"));
        }
        ConfigNM cfg;
        cfg[QStringLiteral("connection")] = { { QStringLiteral("id"), ssid }, { QStringLiteral("type"), QStringLiteral("802-11-wireless") } };
        cfg[QStringLiteral("802-11-wireless")] = { { QStringLiteral("ssid"), ssid.toUtf8() }, { QStringLiteral("mode"), QStringLiteral("infrastructure") } };
        QString seg;
        for (const auto &r : std::as_const(m_redes))
            if (r.toMap().value(QStringLiteral("ssid")).toString() == ssid)
                seg = r.toMap().value(QStringLiteral("seguranca")).toString();
        if (seg == QLatin1String("WPA3-SAE"))
            cfg[QStringLiteral("802-11-wireless-security")] = { { QStringLiteral("key-mgmt"), QStringLiteral("sae") }, { QStringLiteral("psk"), senha } };
        else if (seg == QLatin1String("WEP"))
            cfg[QStringLiteral("802-11-wireless-security")] = { { QStringLiteral("key-mgmt"), QStringLiteral("none") }, { QStringLiteral("wep-key0"), senha },
                                                                { QStringLiteral("wep-key-type"), 1u } };
        else if (seg != QLatin1String("Aberta") && seg != QLatin1String("OWE"))
            cfg[QStringLiteral("802-11-wireless-security")] = { { QStringLiteral("key-mgmt"), QStringLiteral("wpa-psk") }, { QStringLiteral("psk"), senha } };
        chamada = barramento().asyncCall(mensagem(raiz, servico, QStringLiteral("AddAndActivateConnection"),
                                                  { QVariant::fromValue(cfg), QVariant::fromValue(QDBusObjectPath(m_dispositivo)),
                                                    QVariant::fromValue(QDBusObjectPath(QStringLiteral("/"))) }), 30000);
    }
    m_conectando = true;
    m_ssidConectando = ssid;
    emit conectandoChanged();
    auto *w = new QDBusPendingCallWatcher(chamada, this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() == QDBusMessage::ErrorMessage) {
            terminarConexao(false, QStringLiteral("Não foi possível conectar à rede.\n") + r.errorMessage());
            return;
        }
        // ActivateConnection → o; AddAndActivateConnection → (o, o).
        const auto args = r.arguments();
        m_ativacao = args.value(args.size() > 1 ? 1 : 0).value<QDBusObjectPath>().path();
        barramento().connect(servico, m_ativacao, ifaceAtiva, QStringLiteral("StateChanged"), this, SLOT(estadoDaAtivacao(uint, uint)));
        // Se já estava ativa ou terminou antes do sinal chegar.
        const uint estado = prop(m_ativacao, ifaceAtiva, QStringLiteral("State")).toUInt();
        if (estado == 2 || estado >= 3)
            estadoDaAtivacao(estado, 0);
        QTimer::singleShot(45000, this, [this, caminho = m_ativacao]() {
            if (m_conectando && m_ativacao == caminho)
                terminarConexao(false, QStringLiteral("A rede demorou demais para responder."));
        });
    });
}

void Redes::estadoDaAtivacao(uint estado, uint motivo)
{
    // NMActiveConnectionState: 1 ativando, 2 ativa, 3 desativando, 4 desativada.
    if (!m_conectando)
        return;
    if (estado == 2)
        terminarConexao(true, QStringLiteral("Conectado a %1.").arg(m_ssidConectando));
    else if (estado >= 3)
        terminarConexao(false, motivoEmTexto(motivo));
}

void Redes::terminarConexao(bool ok, const QString &mensagem)
{
    if (!m_ativacao.isEmpty())
        barramento().disconnect(servico, m_ativacao, ifaceAtiva, QStringLiteral("StateChanged"), this, SLOT(estadoDaAtivacao(uint, uint)));
    m_ativacao.clear();
    m_conectando = false;
    emit conectandoChanged();
    emit conexaoConcluida(ok, mensagem);
    atualizar();
}

void Redes::esquecer(const QString &ssid)
{
    const QString salvo = caminhoSalvo(ssid);
    if (salvo.isEmpty())
        return;
    chamar(salvo, ifaceConexao, QStringLiteral("Delete"));
    atualizar();
}

void Redes::desconectar()
{
    if (m_dispositivo.isEmpty())
        return;
    chamar(m_dispositivo, ifaceDisp, QStringLiteral("Disconnect"));
    QTimer::singleShot(500, this, &Redes::atualizar);
}
