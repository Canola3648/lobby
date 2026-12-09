#include "estadosistema.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDebug>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJSEngine>
#include <QLocale>
#include <QTimeZone>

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
    atualizarRede();
    if (!m_usarDBus || !bateriaPeloUPower())
        bateriaPeloSys();
}

void EstadoSistema::definirRede(Rede rede, int sinal, const QString &nome)
{
    if (rede == m_rede && sinal == m_sinal && nome == m_nomeRede)
        return;
    m_rede = rede;
    m_sinal = sinal;
    m_nomeRede = nome;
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

int EstadoSistema::wifiPeloNetworkManager(int *sinal, bool *caboNm, QString *nome)
{
    const QString base = QStringLiteral("/org/freedesktop/NetworkManager");
    const QVariant tipo = propriedade(nmServico, base, nmServico, QStringLiteral("PrimaryConnectionType"));
    if (!tipo.isValid())
        return -1; // NetworkManager ausente
    const QString t = tipo.toString();
    *caboNm = t == QLatin1String("802-3-ethernet");
    const auto conexao = propriedade(nmServico, base, nmServico, QStringLiteral("PrimaryConnection")).value<QDBusObjectPath>();
    if (!t.isEmpty())
        *nome = propriedade(nmServico, conexao.path(), nmServico + QStringLiteral(".Connection.Active"), QStringLiteral("Id")).toString();
    if (t != QLatin1String("802-11-wireless"))
        return 0;
    *sinal = 0;
    const auto ap = propriedade(nmServico, conexao.path(), nmServico + QStringLiteral(".Connection.Active"),
                                QStringLiteral("SpecificObject")).value<QDBusObjectPath>();
    if (!ap.path().isEmpty() && ap.path() != QLatin1String("/"))
        *sinal = propriedade(nmServico, ap.path(), nmServico + QStringLiteral(".AccessPoint"), QStringLiteral("Strength")).toInt();
    return 1;
}

void EstadoSistema::atualizarRede()
{
    bool caboNm = false;
    int sinal = 0;
    QString nome, interface;
    const int wifiNm = m_usarDBus ? wifiPeloNetworkManager(&sinal, &caboNm, &nome) : -1;
    if (caboNm)
        definirRede(Cabo, 0, nome.isEmpty() ? QStringLiteral("Cabo") : nome);
    else if (caboConectadoPeloSys(&interface))
        definirRede(Cabo, 0, QStringLiteral("Cabo (%1)").arg(interface));
    else if (wifiNm == 1)
        definirRede(Wifi, sinal, nome);
    else if (wifiNm == -1 && wifiConectadoPeloSys())
        definirRede(Wifi, 0, QStringLiteral("Wi-Fi"));
    else
        definirRede(SemRede, 0);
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

bool EstadoSistema::caboConectadoPeloSys(QString *interface) const
{
    const QDir dir(m_raizSys + QStringLiteral("/class/net"));
    for (const QString &nome : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(nome);
        // Placa física (tem "device"), sem "wireless", com link de verdade.
        if (!QFileInfo::exists(base + QStringLiteral("/device")) || QFileInfo::exists(base + QStringLiteral("/wireless")))
            continue;
        if (lerArquivo(base + QStringLiteral("/operstate")) == QLatin1String("up")
            && lerArquivo(base + QStringLiteral("/carrier")) != QLatin1String("0")) {
            if (interface)
                *interface = nome;
            return true;
        }
    }
    return false;
}

bool EstadoSistema::wifiConectadoPeloSys() const
{
    const QDir dir(m_raizSys + QStringLiteral("/class/net"));
    for (const QString &nome : dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = dir.filePath(nome);
        if (QFileInfo::exists(base + QStringLiteral("/wireless"))
            && lerArquivo(base + QStringLiteral("/operstate")) == QLatin1String("up"))
            return true;
    }
    return false;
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

QString EstadoSistema::idioma() const
{
    const QLocale l = QLocale::system();
    QString idioma = l.nativeLanguageName();
    if (!idioma.isEmpty())
        idioma[0] = idioma[0].toUpper();
    const QString pais = l.nativeTerritoryName();
    return pais.isEmpty() ? idioma : QStringLiteral("%1 (%2)").arg(idioma, pais);
}

QString EstadoSistema::fusoHorario() const
{
    const QTimeZone fuso = QTimeZone::systemTimeZone();
    const QDateTime agora = QDateTime::currentDateTime();
    const int seg = fuso.offsetFromUtc(agora);
    const QString deslocamento = QStringLiteral("UTC%1%2:%3")
                                     .arg(seg < 0 ? QLatin1Char('-') : QLatin1Char('+'))
                                     .arg(qAbs(seg) / 3600, 2, 10, QLatin1Char('0'))
                                     .arg((qAbs(seg) % 3600) / 60, 2, 10, QLatin1Char('0'));
    // "America/Sao_Paulo" -> "Sao Paulo"
    QString cidade = QString::fromUtf8(fuso.id()).section(QLatin1Char('/'), -1).replace(QLatin1Char('_'), QLatin1Char(' '));
    return QStringLiteral("(%1) %2").arg(deslocamento, cidade);
}

void EstadoSistema::energia(const QString &metodo)
{
    m_ultimaEnergia = metodo;
    if (qEnvironmentVariableIntValue("LBLAUNCH_SEM_ENERGIA"))
        return;
    // Assíncrono: o agente do polkit está neste mesmo processo e pode precisar
    // mostrar o cartão de senha (ex.: outro usuário com sessão aberta).
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
                                              QStringLiteral("org.freedesktop.login1.Manager"), metodo);
    msg << true; // interactive
    auto *w = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(msg, 120000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, metodo](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        QDBusPendingReply<> r = *w;
        if (r.isError()) {
            qWarning() << "logind" << metodo << r.error().message();
            emit energiaFalhou(metodo == QLatin1String("Reboot") ? QStringLiteral("Não foi possível reiniciar o computador.")
                                                                 : QStringLiteral("Não foi possível desligar o computador."));
        }
    });
}
