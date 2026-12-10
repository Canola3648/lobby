#include "internet.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJSEngine>
#include <QPointer>
#include <QThreadPool>
#include <QTimer>

#include <arpa/inet.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {
const char *testServer = "deb.debian.org";

// 0 = ok, 1 = sem DNS, 2 = sem acesso. *ms = tempo da conexão.
int test(qint64 *ms)
{
    addrinfo hint {};
    hint.ai_socktype = SOCK_STREAM;
    addrinfo *res = nullptr;
    if (getaddrinfo(testServer, "443", &hint, &res) != 0 || !res)
        return 1;
    int result = 2;
    for (addrinfo *a = res; a && result != 0; a = a->ai_next) {
        const int s = socket(a->ai_family, a->ai_socktype | SOCK_NONBLOCK | SOCK_CLOEXEC, a->ai_protocol);
        if (s < 0)
            continue;
        QElapsedTimer t;
        t.start();
        if (::connect(s, a->ai_addr, a->ai_addrlen) == 0 || errno == EINPROGRESS) {
            pollfd p { s, POLLOUT, 0 };
            int error = 0;
            socklen_t tam = sizeof error;
            if (poll(&p, 1, 5000) == 1 && getsockopt(s, SOL_SOCKET, SO_ERROR, &error, &tam) == 0 && error == 0) {
                result = 0;
                *ms = t.elapsed();
            }
        }
        ::close(s);
    }
    freeaddrinfo(res);
    return result;
}
} // namespace

Internet::Internet(QObject *parent)
    : QObject(parent)
{
    refresh();
    auto *timer = new QTimer(this);
    timer->setInterval(10000);
    connect(timer, &QTimer::timeout, this, &Internet::refresh);
    timer->start();
}

Internet *Internet::instance()
{
    static Internet *single = new Internet(nullptr);
    return single;
}

Internet *Internet::create(QQmlEngine *, QJSEngine *)
{
    auto *i = instance();
    QJSEngine::setObjectOwnership(i, QJSEngine::CppOwnership);
    return i;
}

void Internet::defaultRoute(const QString &content, QString *interface, QString *gateway)
{
    interface->clear();
    gateway->clear();
    int bestMetric = INT_MAX;
    const auto tableRows = content.split(QLatin1Char('\n'));
    for (const QString &l : tableRows) {
        const auto c = l.split(QLatin1Char('\t'), Qt::SkipEmptyParts);
        // Iface Destination Gateway Flags RefCnt Use Metric Mask ...
        if (c.size() < 8 || c[1] != QLatin1String("00000000") || c[7] != QLatin1String("00000000"))
            continue;
        const int metric = c[6].toInt();
        if (metric >= bestMetric)
            continue;
        bestMetric = metric;
        *interface = c[0];
        bool ok = false;
        const quint32 g = c[2].toUInt(&ok, 16); // ordem de rede, escrita como inteiro local
        if (ok && g) {
            in_addr a;
            a.s_addr = g;
            *gateway = QString::fromLatin1(inet_ntoa(a));
        }
    }
}

QStringList Internet::dnsServers(const QString &content)
{
    QStringList v4, v6;
    for (const QString &l : content.split(QLatin1Char('\n'))) {
        const QStringList c = l.simplified().split(QLatin1Char(' '));
        if (c.size() < 2 || c[0] != QLatin1String("nameserver") || c[1].startsWith(QLatin1String("127.")))
            continue;
        (c[1].contains(QLatin1Char(':')) ? v6 : v4) << c[1].section(QLatin1Char('%'), 0, 0);
    }
    return v4 + v6;
}

void Internet::refresh()
{
    QString iface, gw, ip, mac, mask;
    QStringList dns;
    QFile route(QStringLiteral("/proc/net/route"));
    if (route.open(QIODevice::ReadOnly))
        defaultRoute(QString::fromLatin1(route.readAll()), &iface, &gw);
    if (!iface.isEmpty()) {
        ifaddrs *list = nullptr;
        if (getifaddrs(&list) == 0) {
            for (ifaddrs *i = list; i; i = i->ifa_next) {
                if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || iface != QLatin1String(i->ifa_name))
                    continue;
                char buf[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in *>(i->ifa_addr)->sin_addr, buf, sizeof buf);
                ip = QString::fromLatin1(buf);
                if (i->ifa_netmask) {
                    inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in *>(i->ifa_netmask)->sin_addr, buf, sizeof buf);
                    mask = QString::fromLatin1(buf);
                }
                break;
            }
            freeifaddrs(list);
        }
        QFile f(QStringLiteral("/sys/class/net/%1/address").arg(iface));
        if (f.open(QIODevice::ReadOnly))
            mac = QString::fromLatin1(f.readAll()).trimmed().toUpper();
        // Com o systemd-resolved o /etc/resolv.conf só tem o 127.0.0.53: o
        // NetworkManager guarda os servidores de verdade à parte.
        for (const char *fileObj : { "/run/NetworkManager/no-stub-resolv.conf", "/etc/resolv.conf" }) {
            QFile r(QString::fromLatin1(fileObj));
            if (r.open(QIODevice::ReadOnly) && !(dns = dnsServers(QString::fromLatin1(r.readAll()))).isEmpty())
                break;
        }
    }
    if (iface != m_interface || ip != m_ip || mac != m_mac || gw != m_gateway || mask != m_mask || dns != m_dns) {
        m_mask = mask;
        m_dns = dns;
        m_interface = iface;
        m_ip = ip;
        m_mac = mac;
        m_gateway = gw;
        emit detailsChanged();
    }
}

void Internet::testConnection()
{
    if (m_testing)
        return;
    m_testing = true;
    emit testingChanged();
    QPointer<Internet> self(this);
    QThreadPool::globalInstance()->start([self]() {
        qint64 ms = 0;
        const int r = test(&ms);
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, r, ms]() {
            if (!self) return;
            self->m_testing = false;
            emit self->testingChanged();
            self->refresh();
            if (r == 0)
                emit self->doneTest(true, QStringLiteral("Conexão com a internet bem-sucedida.\nTempo de resposta: %1 ms.").arg(ms));
            else if (r == 1)
                emit self->doneTest(false, QStringLiteral("Não foi possível encontrar o servidor de teste.\nConfira o cabo ou a rede Wi-Fi e o DNS."));
            else
                emit self->doneTest(false, QStringLiteral("Sem acesso à internet.\nA rede está conectada, mas o servidor de teste não respondeu."));
        });
    });
}
