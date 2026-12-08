#include "favoritos.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>

#include <unistd.h>

namespace {
QString pastaApp()
{
    // ~/.local/share/lblaunch/lblaunch-browser (organização/aplicativo do navegador).
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/lblaunch/lblaunch-browser");
}

QSettings configuracao()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch-browser"));
}
} // namespace

Favoritos::Favoritos(const QString &arquivo, QObject *parent)
    : QObject(parent)
    , m_arquivo(arquivo.isEmpty() ? pastaApp() + QStringLiteral("/favoritos.json") : arquivo)
{
    QFile f(m_arquivo);
    if (f.open(QIODevice::ReadOnly))
        for (const QJsonValue &v : QJsonDocument::fromJson(f.readAll()).array())
            if (v.isObject() && !v[QStringLiteral("endereco")].toString().isEmpty())
                m_lista.append(v.toObject().toVariantMap());
}

bool Favoritos::contem(const QString &endereco) const
{
    for (const QVariant &v : m_lista)
        if (v.toMap().value(QStringLiteral("endereco")).toString() == endereco)
            return true;
    return false;
}

void Favoritos::adicionar(const QString &titulo, const QString &endereco)
{
    if (endereco.isEmpty() || endereco.startsWith(QLatin1String("qrc:")))
        return;
    for (qsizetype i = 0; i < m_lista.size(); ++i)
        if (m_lista.at(i).toMap().value(QStringLiteral("endereco")).toString() == endereco) {
            m_lista.removeAt(i);
            break;
        }
    m_lista.prepend(QVariantMap{ { QStringLiteral("titulo"), titulo.isEmpty() ? endereco : titulo },
                                 { QStringLiteral("endereco"), endereco } });
    salvar();
    emit listaChanged();
}

void Favoritos::remover(const QString &endereco)
{
    for (qsizetype i = 0; i < m_lista.size(); ++i)
        if (m_lista.at(i).toMap().value(QStringLiteral("endereco")).toString() == endereco) {
            m_lista.removeAt(i);
            salvar();
            emit listaChanged();
            return;
        }
}

void Favoritos::salvar() const
{
    QDir().mkpath(QFileInfo(m_arquivo).absolutePath());
    QJsonArray a;
    for (const QVariant &v : m_lista)
        a.append(QJsonObject::fromVariantMap(v.toMap()));
    QSaveFile f(m_arquivo);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(a).toJson());
        f.commit();
    }
}

// --- DadosNavegacao -------------------------------------------------------------

QString DadosNavegacao::pastaDados()
{
    return pastaApp() + QStringLiteral("/QtWebEngine/lblaunch");
}

QString DadosNavegacao::pastaCache()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)
        + QStringLiteral("/lblaunch/lblaunch-browser/QtWebEngine/lblaunch");
}

void DadosNavegacao::limparSePedido()
{
    QSettings c = configuracao();
    if (!c.value(QStringLiteral("navegador/limparAoAbrir"), false).toBool())
        return;
    QDir(pastaDados()).removeRecursively();
    QDir(pastaCache()).removeRecursively();
    c.remove(QStringLiteral("navegador/limparAoAbrir"));
    c.sync();
}

void DadosNavegacao::limparEReabrir(const QString &enderecoAtual)
{
    {
        QSettings c = configuracao();
        c.setValue(QStringLiteral("navegador/limparAoAbrir"), true);
        c.setValue(QStringLiteral("navegador/avisoAoAbrir"), QStringLiteral("Os dados de navegação foram apagados."));
        c.sync();
    }
    // Mesmo processo (o shell continua vendo o mesmo programa aberto).
    const QByteArray programa = QCoreApplication::applicationFilePath().toLocal8Bit();
    const QByteArray endereco = enderecoAtual.toLocal8Bit();
    if (endereco.isEmpty() || endereco.startsWith("qrc:")) {
        char *const args[] = { const_cast<char *>(programa.constData()), nullptr };
        ::execv(programa.constData(), args);
    } else {
        char *const args[] = { const_cast<char *>(programa.constData()), const_cast<char *>(endereco.constData()), nullptr };
        ::execv(programa.constData(), args);
    }
    // Se o exec falhar, apaga na próxima vez que abrir.
    QCoreApplication::quit();
}
