#include "brilho.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QJSEngine>

Brilho::Brilho(const QString &raizSys, QObject *parent)
    : QObject(parent)
    , m_raiz(raizSys + QStringLiteral("/class/backlight"))
{
    // Preferência do kernel: firmware > platform > raw.
    int melhor = 99;
    const QStringList nomes = QDir(m_raiz).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &n : nomes) {
        QFile f(m_raiz + QLatin1Char('/') + n + QStringLiteral("/type"));
        const QString tipo = f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()).trimmed() : QString();
        const int ordem = tipo == QLatin1String("firmware") ? 0 : tipo == QLatin1String("platform") ? 1 : 2;
        if (ordem < melhor) {
            melhor = ordem;
            m_nome = n;
        }
    }
    if (!m_nome.isEmpty()) {
        m_maximo = lerInteiro(QStringLiteral("max_brightness"));
        if (m_maximo <= 0)
            m_nome.clear();
    }
}

Brilho *Brilho::instancia()
{
    static Brilho *unico = new Brilho(QStringLiteral("/sys"), nullptr);
    return unico;
}

Brilho *Brilho::create(QQmlEngine *, QJSEngine *)
{
    auto *b = instancia();
    QJSEngine::setObjectOwnership(b, QJSEngine::CppOwnership);
    return b;
}

int Brilho::lerInteiro(const QString &arquivo) const
{
    QFile f(m_raiz + QLatin1Char('/') + m_nome + QLatin1Char('/') + arquivo);
    return f.open(QIODevice::ReadOnly) ? QString::fromLatin1(f.readAll()).trimmed().toInt() : -1;
}

int Brilho::valor() const
{
    if (!disponivel())
        return 0;
    const int bruto = m_atual >= 0 ? m_atual : lerInteiro(QStringLiteral("brightness"));
    return qBound(0, qRound(bruto * 100.0 / m_maximo), 100);
}

void Brilho::definir(int porcento)
{
    if (!disponivel())
        return;
    // Nunca apaga de vez: mínimo de 5%.
    porcento = qBound(5, porcento, 100);
    const int bruto = qMax(1, qRound(porcento * m_maximo / 100.0));
    auto msg = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1/session/auto"),
                                              QStringLiteral("org.freedesktop.login1.Session"), QStringLiteral("SetBrightness"));
    msg << QStringLiteral("backlight") << m_nome << static_cast<uint>(bruto);
    const QDBusMessage r = QDBusConnection::systemBus().call(msg, QDBus::Block, 2000);
    if (r.type() == QDBusMessage::ErrorMessage) {
        // Sem logind (testes): grava direto, se der.
        QFile f(m_raiz + QLatin1Char('/') + m_nome + QStringLiteral("/brightness"));
        if (!f.open(QIODevice::WriteOnly) || f.write(QByteArray::number(bruto)) < 0)
            return;
    }
    m_atual = bruto;
    emit valorChanged();
}
