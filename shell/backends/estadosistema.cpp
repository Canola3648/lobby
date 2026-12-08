#include "estadosistema.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJSEngine>
#include <QLocale>

namespace {
constexpr int intervaloLeituraMs = 10000;

QString lerArquivo(const QString &caminho)
{
    QFile f(caminho);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(f.readAll()).trimmed();
}

QVariant propriedade(const QString &servico, const QString &caminho, const QString &interface, const QString &nome)
{
    QDBusInterface props(servico, caminho, QStringLiteral("org.freedesktop.DBus.Properties"), QDBusConnection::systemBus());
    if (!props.isValid())
        return {};
    QDBusReply<QVariant> r = props.call(QStringLiteral("Get"), interface, nome);
    return r.isValid() ? r.value() : QVariant();
}

const QString nmServico = QStringLiteral("org.freedesktop.NetworkManager");
const QString upServico = QStringLiteral("org.freedesktop.UPower");
} // namespace

EstadoSistema::EstadoSistema(const QString &raizSys, bool usarDBus, QObject *parent)
    : QObject(parent)
    , m_raizSys(raizSys)
    , m_usarDBus(usarDBus)
{
    m_relogio.setSingleShot(true);
    connect(&m_relogio, &QTimer::timeout, this, &EstadoSistema::atualizarHora);
    atualizarHora();

    connect(&m_leitura, &QTimer::timeout, this, &EstadoSistema::atualizar);
    m_leitura.start(intervaloLeituraMs);

    if (m_usarDBus) {
        // Reage na hora a mudanças; a leitura periódica cobre o resto.
        auto bus = QDBusConnection::systemBus();
        bus.connect(nmServico, QStringLiteral("/org/freedesktop/NetworkManager"), QStringLiteral("org.freedesktop.NetworkManager"),
                    QStringLiteral("StateChanged"), this, SLOT(atualizar()));
        bus.connect(upServico, QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice"),
                    QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"), this, SLOT(atualizar()));
    }
    atualizar();
}

EstadoSistema *EstadoSistema::instancia()
{
    static EstadoSistema *unico = new EstadoSistema(QStringLiteral("/sys"), true, nullptr);
    return unico;
}

EstadoSistema *EstadoSistema::create(QQmlEngine *, QJSEngine *)
{
    auto *e = instancia();
    QJSEngine::setObjectOwnership(e, QJSEngine::CppOwnership);
    return e;
}

void EstadoSistema::atualizarHora()
{
    const QDateTime agora = QDateTime::currentDateTime();
    const QString nova = agora.toString(QStringLiteral("HH:mm"));
    if (nova != m_hora) {
        m_hora = nova;
        emit horaChanged();
    }
    // Acorda logo depois da virada do minuto.
    const QTime t = agora.time();
    m_relogio.start((60 - t.second()) * 1000 - t.msec() + 50);
}

void EstadoSistema::atualizar()
{
    if (!m_usarDBus || !redePeloNetworkManager())
        redePeloSys();
    if (!m_usarDBus || !bateriaPeloUPower())
        bateriaPeloSys();
}

void EstadoSistema::definirRede(Rede rede, int sinal)
{
    if (rede == m_rede && sinal == m_sinal)
        return;
    m_rede = rede;
    m_sinal = sinal;
    emit redeChanged();
}

void EstadoSistema::definirBateria(bool presente, int percentual, bool carregando)
{
    if (presente == m_bateriaPresente && percentual == m_bateria && carregando == m_carregando)
        return;
    m_bateriaPresente = presente;
    m_bateria = percentual;
    m_carregando = carregando;
    emit bateriaChanged();
}

bool EstadoSistema::redePeloNetworkManager()
{
    const QString base = QStringLiteral("/org/freedesktop/NetworkManager");
    const QVariant tipo = propriedade(nmServico, base, nmServico, QStringLiteral("PrimaryConnectionType"));
    if (!tipo.isValid())
        return false; // NetworkManager ausente
    const QString t = tipo.toString();
    if (t == QLatin1String("802-11-wireless")) {
        int sinal = 0;
        const auto conexao = propriedade(nmServico, base, nmServico, QStringLiteral("PrimaryConnection")).value<QDBusObjectPath>();
        const auto aps = propriedade(nmServico, conexao.path(), nmServico + QStringLiteral(".Connection.Active"),
                                     QStringLiteral("SpecificObject")).value<QDBusObjectPath>();
        if (!aps.path().isEmpty() && aps.path() != QLatin1String("/"))
            sinal = propriedade(nmServico, aps.path(), nmServico + QStringLiteral(".AccessPoint"), QStringLiteral("Strength")).toInt();
        definirRede(Wifi, sinal);
    } else if (t.isEmpty()) {
        definirRede(SemRede, 0);
    } else {
        definirRede(Cabo, 0);
    }
    return true;
}

bool EstadoSistema::bateriaPeloUPower()
{
    const QString caminho = QStringLiteral("/org/freedesktop/UPower/devices/DisplayDevice");
    const QString iface = QStringLiteral("org.freedesktop.UPower.Device");
    const QVariant presente = propriedade(upServico, caminho, iface, QStringLiteral("IsPresent"));
    if (!presente.isValid())
        return false; // UPower ausente
    const int pct = qRound(propriedade(upServico, caminho, iface, QStringLiteral("Percentage")).toDouble());
    const uint estado = propriedade(upServico, caminho, iface, QStringLiteral("State")).toUInt();
    // 1 = carregando, 4 = carga completa (na tomada)
    definirBateria(presente.toBool(), pct, estado == 1 || estado == 4);
    return true;
}

void EstadoSistema::redePeloSys()
{
    const QDir dir(m_raizSys + QStringLiteral("/class/net"));
    Rede melhor = SemRede;
    int sinal = 0;
    for (const QString &nome : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (nome == QLatin1String("lo"))
            continue;
        const QString base = dir.filePath(nome);
        if (lerArquivo(base + QStringLiteral("/operstate")) != QLatin1String("up"))
            continue;
        if (QFileInfo::exists(base + QStringLiteral("/wireless"))) {
            if (melhor == SemRede) {
                melhor = Wifi;
                sinal = 0;
            }
        } else if (QFileInfo::exists(base + QStringLiteral("/device"))) {
            melhor = Cabo; // cabo ganha do Wi-Fi, como no NetworkManager
        }
    }
    definirRede(melhor, sinal);
}

void EstadoSistema::bateriaPeloSys()
{
    const QDir dir(m_raizSys + QStringLiteral("/class/power_supply"));
    for (const QString &nome : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(nome);
        if (lerArquivo(base + QStringLiteral("/type")) != QLatin1String("Battery"))
            continue;
        if (lerArquivo(base + QStringLiteral("/present")) == QLatin1String("0"))
            continue;
        const int pct = lerArquivo(base + QStringLiteral("/capacity")).toInt();
        const QString status = lerArquivo(base + QStringLiteral("/status"));
        definirBateria(true, pct, status == QLatin1String("Charging") || status == QLatin1String("Full"));
        return;
    }
    definirBateria(false, 0, false);
}
