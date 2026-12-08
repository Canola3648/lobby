#include "bluetooth.h"

#include <functional>
#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusServiceWatcher>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusVariant>
#include <QJSEngine>
#include <QLoggingCategory>
#include <QTimer>

#include <algorithm>

Q_LOGGING_CATEGORY(logBt, "lblaunch.bluetooth")

using Interfaces = QMap<QString, QVariantMap>;
using Objetos = QMap<QDBusObjectPath, Interfaces>;
Q_DECLARE_METATYPE(Interfaces)
Q_DECLARE_METATYPE(Objetos)

namespace {
const QString bluez = QStringLiteral("org.bluez");
const QString ifaceAdaptador = QStringLiteral("org.bluez.Adapter1");
const QString ifaceDispositivo = QStringLiteral("org.bluez.Device1");
const QString caminhoAgente = QStringLiteral("/lblaunch/agente");

QDBusConnection barramento() { return QDBusConnection::systemBus(); }

// Só fala com o BlueZ se ele já estiver rodando: sem adaptador, pedir o
// serviço faria o D-Bus tentar ativá-lo e travar a interface até o timeout.
bool bluezRodando()
{
    auto *i = barramento().interface();
    return i && i->isServiceRegistered(bluez).value();
}

QDBusMessage mensagem(const QString &caminho, const QString &iface, const QString &metodo, const QVariantList &args = {})
{
    auto m = QDBusMessage::createMethodCall(bluez, caminho, iface, metodo);
    m.setArguments(args);
    return m;
}

void definirProp(const QString &caminho, const QString &iface, const QString &nome, const QVariant &valor)
{
    barramento().call(mensagem(caminho, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Set"),
                               { iface, nome, QVariant::fromValue(QDBusVariant(valor)) }), QDBus::Block, 2000);
}

QString erroEmTexto(const QString &nome)
{
    if (nome.endsWith(QLatin1String("AuthenticationFailed")) || nome.endsWith(QLatin1String("AuthenticationRejected")))
        return QStringLiteral("O pareamento foi recusado pelo dispositivo.");
    if (nome.endsWith(QLatin1String("AuthenticationTimeout")) || nome.endsWith(QLatin1String("ConnectionAttemptFailed")))
        return QStringLiteral("O dispositivo não respondeu. Deixe-o no modo de pareamento e tente de novo.");
    if (nome.endsWith(QLatin1String("NotReady")))
        return QStringLiteral("O Bluetooth está desligado.");
    if (nome.endsWith(QLatin1String("AlreadyExists")))
        return QStringLiteral("O dispositivo já está pareado.");
    return QStringLiteral("Não foi possível concluir. Tente de novo.");
}

// Agente de pareamento: aceita tudo (fones e controles não têm tela nem
// teclado). Códigos fixos para os poucos aparelhos antigos que pedem PIN.
class Agente : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Agent1")
public:
    explicit Agente(QObject *pai) : QDBusAbstractAdaptor(pai) {}
public slots:
    void Release() {}
    QString RequestPinCode(const QDBusObjectPath &) { return QStringLiteral("0000"); }
    void DisplayPinCode(const QDBusObjectPath &, const QString &) {}
    uint RequestPasskey(const QDBusObjectPath &) { return 0; }
    void DisplayPasskey(const QDBusObjectPath &, uint, ushort) {}
    void RequestConfirmation(const QDBusObjectPath &, uint) {}
    void RequestAuthorization(const QDBusObjectPath &) {}
    void AuthorizeService(const QDBusObjectPath &, const QString &) {}
    void Cancel() {}
};
} // namespace

Bluetooth::Bluetooth(QObject *parent)
    : QObject(parent)
    , m_atraso(new QTimer(this))
    , m_fimDaBusca(new QTimer(this))
{
    qDBusRegisterMetaType<Interfaces>();
    qDBusRegisterMetaType<Objetos>();
    m_atraso->setSingleShot(true);
    m_atraso->setInterval(200);
    connect(m_atraso, &QTimer::timeout, this, &Bluetooth::atualizar);
    m_fimDaBusca->setSingleShot(true);
    m_fimDaBusca->setInterval(30000);
    connect(m_fimDaBusca, &QTimer::timeout, this, &Bluetooth::pararDeProcurar);

    auto bus = barramento();
    bus.connect(bluez, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("InterfacesAdded"), this, SLOT(algoMudou()));
    bus.connect(bluez, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"), QStringLiteral("InterfacesRemoved"), this, SLOT(algoMudou()));
    // Mudanças de qualquer dispositivo ou adaptador (conectado, ligado...).
    bus.connect(bluez, QString(), QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("PropertiesChanged"), this, SLOT(algoMudou()));

    auto *agente = new QObject(this);
    new Agente(agente);
    bus.registerObject(caminhoAgente, agente);
    // O BlueZ pode subir depois (ou reiniciar): registra o agente de novo.
    auto *vigia = new QDBusServiceWatcher(bluez, bus, QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration, this);
    connect(vigia, &QDBusServiceWatcher::serviceRegistered, this, [this]() { registrarAgente(); algoMudou(); });
    connect(vigia, &QDBusServiceWatcher::serviceUnregistered, this, &Bluetooth::algoMudou);
    registrarAgente();
    atualizar();
}

Bluetooth *Bluetooth::instancia()
{
    static Bluetooth *unico = new Bluetooth(nullptr);
    return unico;
}

Bluetooth *Bluetooth::create(QQmlEngine *, QJSEngine *)
{
    auto *b = instancia();
    QJSEngine::setObjectOwnership(b, QJSEngine::CppOwnership);
    return b;
}

QString Bluetooth::tipoDoDispositivo(const QString &icone, uint classe)
{
    if (icone == QLatin1String("input-gaming"))
        return QStringLiteral("controle");
    if (icone.startsWith(QLatin1String("audio-")))
        return QStringLiteral("audio");
    // Classe do dispositivo (Bluetooth CoD): classe maior em bits 8-12.
    const uint maior = (classe >> 8) & 0x1f;
    if (maior == 0x04)
        return QStringLiteral("audio");
    if (maior == 0x05 && ((classe >> 2) & 0x0f) == 0x02)
        return QStringLiteral("controle");
    return QStringLiteral("outro");
}

void Bluetooth::registrarAgente()
{
    if (!bluezRodando())
        return;
    for (const char *metodo : { "RegisterAgent", "RequestDefaultAgent" }) {
        auto msg = QDBusMessage::createMethodCall(bluez, QStringLiteral("/org/bluez"), QStringLiteral("org.bluez.AgentManager1"),
                                                  QString::fromLatin1(metodo));
        msg << QVariant::fromValue(QDBusObjectPath(caminhoAgente));
        if (qstrcmp(metodo, "RegisterAgent") == 0)
            msg << QStringLiteral("NoInputNoOutput");
        barramento().call(msg, QDBus::Block, 2000);
    }
}

void Bluetooth::algoMudou()
{
    m_atraso->start();
}

void Bluetooth::atualizar()
{
    QDBusReply<Objetos> r;
    if (bluezRodando()) {
        const auto msg = QDBusMessage::createMethodCall(bluez, QStringLiteral("/"), QStringLiteral("org.freedesktop.DBus.ObjectManager"),
                                                        QStringLiteral("GetManagedObjects"));
        r = barramento().call(msg, QDBus::Block, 2000);
    }
    QString adaptador;
    bool ligado = false, procurando = false;
    QList<QVariantMap> lista;
    if (r.isValid()) {
        const Objetos objetos = r.value();
        for (auto it = objetos.cbegin(); it != objetos.cend(); ++it) {
            if (adaptador.isEmpty() && it.value().contains(ifaceAdaptador)) {
                adaptador = it.key().path();
                const QVariantMap a = it.value().value(ifaceAdaptador);
                ligado = a.value(QStringLiteral("Powered")).toBool();
                procurando = a.value(QStringLiteral("Discovering")).toBool();
            }
        }
        for (auto it = objetos.cbegin(); it != objetos.cend(); ++it) {
            if (!it.value().contains(ifaceDispositivo))
                continue;
            const QVariantMap d = it.value().value(ifaceDispositivo);
            if (d.value(QStringLiteral("Adapter")).value<QDBusObjectPath>().path() != adaptador)
                continue;
            const QString nome = d.value(QStringLiteral("Alias")).toString();
            const bool pareado = d.value(QStringLiteral("Paired")).toBool();
            // Na busca, sem nome não ajuda ninguém.
            if (!pareado && (nome.isEmpty() || !d.contains(QStringLiteral("Name"))))
                continue;
            lista.append({ { QStringLiteral("caminho"), it.key().path() },
                           { QStringLiteral("nome"), nome },
                           { QStringLiteral("tipo"), tipoDoDispositivo(d.value(QStringLiteral("Icon")).toString(), d.value(QStringLiteral("Class")).toUInt()) },
                           { QStringLiteral("pareado"), pareado },
                           { QStringLiteral("conectado"), d.value(QStringLiteral("Connected")).toBool() },
                           { QStringLiteral("sinal"), d.value(QStringLiteral("RSSI")).toInt() } });
        }
    }
    std::sort(lista.begin(), lista.end(), [](const QVariantMap &a, const QVariantMap &b) {
        const auto chave = [](const QVariantMap &m) {
            return std::make_tuple(!m.value(QStringLiteral("conectado")).toBool(), !m.value(QStringLiteral("pareado")).toBool(),
                                   m.value(QStringLiteral("nome")).toString().toLower());
        };
        return chave(a) < chave(b);
    });
    m_adaptador = adaptador;
    m_ligado = ligado;
    m_procurando = procurando;
    m_dispositivos.clear();
    for (const auto &m : lista)
        m_dispositivos.append(m);
    emit mudou();
}

void Bluetooth::definirOcupado(bool o)
{
    if (m_ocupado != o) {
        m_ocupado = o;
        emit ocupadoChanged();
    }
}

void Bluetooth::ligar(bool ligado)
{
    if (m_adaptador.isEmpty())
        return;
    definirProp(m_adaptador, ifaceAdaptador, QStringLiteral("Powered"), ligado);
    algoMudou();
}

void Bluetooth::procurar()
{
    if (m_adaptador.isEmpty())
        return;
    if (!m_ligado)
        ligar(true);
    barramento().asyncCall(mensagem(m_adaptador, ifaceAdaptador, QStringLiteral("StartDiscovery")));
    m_fimDaBusca->start();
}

void Bluetooth::pararDeProcurar()
{
    m_fimDaBusca->stop();
    if (m_adaptador.isEmpty())
        return;
    barramento().asyncCall(mensagem(m_adaptador, ifaceAdaptador, QStringLiteral("StopDiscovery")));
}

void Bluetooth::chamar(const QString &caminho, const QString &iface, const QString &metodo, const QString &sucesso,
                       std::function<void()> depois)
{
    definirOcupado(true);
    auto *w = new QDBusPendingCallWatcher(barramento().asyncCall(mensagem(caminho, iface, metodo), 60000), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, sucesso, depois, metodo](QDBusPendingCallWatcher *w) {
        w->deleteLater();
        const QDBusMessage r = w->reply();
        if (r.type() == QDBusMessage::ErrorMessage) {
            qCWarning(logBt) << metodo << r.errorName() << r.errorMessage();
            definirOcupado(false);
            emit operacaoConcluida(false, erroEmTexto(r.errorName()));
        } else if (depois) {
            depois();
        } else {
            definirOcupado(false);
            emit operacaoConcluida(true, sucesso);
        }
        algoMudou();
    });
}

void Bluetooth::conectar(const QString &caminho)
{
    pararDeProcurar();
    bool pareado = false;
    for (const auto &d : std::as_const(m_dispositivos))
        if (d.toMap().value(QStringLiteral("caminho")).toString() == caminho)
            pareado = d.toMap().value(QStringLiteral("pareado")).toBool();
    auto conectarDepois = [this, caminho]() {
        definirProp(caminho, ifaceDispositivo, QStringLiteral("Trusted"), true);
        chamar(caminho, ifaceDispositivo, QStringLiteral("Connect"), QStringLiteral("Dispositivo conectado."));
    };
    if (pareado)
        conectarDepois();
    else
        chamar(caminho, ifaceDispositivo, QStringLiteral("Pair"), QString(), conectarDepois);
}

void Bluetooth::desconectar(const QString &caminho)
{
    chamar(caminho, ifaceDispositivo, QStringLiteral("Disconnect"), QStringLiteral("Dispositivo desconectado."));
}

void Bluetooth::esquecer(const QString &caminho)
{
    if (m_adaptador.isEmpty())
        return;
    barramento().call(mensagem(m_adaptador, ifaceAdaptador, QStringLiteral("RemoveDevice"), { QVariant::fromValue(QDBusObjectPath(caminho)) }),
                      QDBus::Block, 2000);
    algoMudou();
}

int Bluetooth::esquecerControles()
{
    int total = 0;
    for (const auto &d : std::as_const(m_dispositivos)) {
        const QVariantMap m = d.toMap();
        if (m.value(QStringLiteral("pareado")).toBool() && m.value(QStringLiteral("tipo")).toString() == QLatin1String("controle")) {
            esquecer(m.value(QStringLiteral("caminho")).toString());
            ++total;
        }
    }
    return total;
}

#include "bluetooth.moc"
