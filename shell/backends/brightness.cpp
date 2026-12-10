#include "brightness.h"
#include "settings.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QJSEngine>

Brightness::Brightness(const QString &sysRoot, QObject *parent)
    : QObject(parent)
    , m_root(sysRoot + QStringLiteral("/class/backlight"))
{
    // Kernel preference: firmware > platform > raw.
    int best = 99;
    const QStringList names = QDir(m_root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &n : names) {
        QFile f(m_root + QLatin1Char('/') + n + QStringLiteral("/type"));
        const QString type = f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()).trimmed() : QString();
        const int order = type == QLatin1String("firmware") ? 0 : type == QLatin1String("platform") ? 1 : 2;
        if (order < best) {
            best = order;
            m_name = n;
        }
    }
    if (!m_name.isEmpty()) {
        m_max = readInt(QStringLiteral("max_brightness"));
        if (m_max <= 0)
            m_name.clear();
    }
    // Software brightness: follows "Reset settings".
    connect(Settings::instance(), &Settings::changed, this, [this](const QString &key) {
        if (!isAvailable() && (key.isEmpty() || key == QLatin1String("brightness/software")))
            emit valueChanged();
    });
}

Brightness *Brightness::instance()
{
    static Brightness *single = new Brightness(QStringLiteral("/sys"), nullptr);
    return single;
}

Brightness *Brightness::create(QQmlEngine *, QJSEngine *)
{
    auto *b = instance();
    QJSEngine::setObjectOwnership(b, QJSEngine::CppOwnership);
    return b;
}

int Brightness::readInt(const QString &file) const
{
    QFile f(m_root + QLatin1Char('/') + m_name + QLatin1Char('/') + file);
    return f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()).trimmed().toInt() : -1;
}

int Brightness::value() const
{
    if (!isAvailable())
        return Settings::instance()->value(QStringLiteral("brightness/software")).toInt();
    const int raw = m_current >= 0 ? m_current : readInt(QStringLiteral("brightness"));
    return qBound(0, qRound(raw * 100.0 / m_max), 100);
}

qreal Brightness::veil() const
{
    if (isAvailable())
        return 0;
    // 100% = no veil; minimum = 70% black.
    return (100 - qBound(softwareMinimum, value(), 100)) / 100.0 * (0.7 / (1.0 - softwareMinimum / 100.0));
}

void Brightness::set(int percent)
{
    if (!isAvailable()) {
        Settings::instance()->set(QStringLiteral("brightness/software"), qBound(softwareMinimum, percent, 100));
        emit valueChanged();
        return;
    }
    // Never turns off completely: minimum of 5%.
    percent = qBound(5, percent, 100);
    const int raw = qMax(1, qRound(percent * m_max / 100.0));
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1/session/auto"),
                                              QStringLiteral("org.freedesktop.login1.Session"), QStringLiteral("SetBrightness"));
    msg << QStringLiteral("backlight") << m_name << static_cast<uint>(raw);
    const QDBusMessage r = QDBusConnection::systemBus().call(msg, QDBus::Block, 2000);
    if (r.type() == QDBusMessage::ErrorMessage) {
        // Without logind (tests): writes directly, if possible.
        QFile f(m_root + QLatin1Char('/') + m_name + QStringLiteral("/brightness"));
        if (!f.open(QIODevice::WriteOnly) || f.write(QByteArray::number(raw)) < 0)
            return;
    }
    m_current = raw;
    emit valueChanged();
}
