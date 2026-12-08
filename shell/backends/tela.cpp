#include "tela.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QLoggingCategory>
#include <xf86drm.h>
#include <xf86drmMode.h>

Q_LOGGING_CATEGORY(lcTela, "lblaunch.tela")

namespace {
// Descritores abertos por este processo que apontam para /dev/dri/card* e são master.
QList<int> descritoresDrmMaster()
{
    QList<int> fds;
    const QDir dir(QStringLiteral("/proc/self/fd"));
    for (const QString &nome : dir.entryList(QDir::Files | QDir::System)) {
        const QString alvo = QFileInfo(dir.filePath(nome)).symLinkTarget();
        if (!alvo.startsWith(QLatin1String("/dev/dri/card")))
            continue;
        const int fd = nome.toInt();
        if (drmIsMaster(fd))
            fds.append(fd);
    }
    return fds;
}
} // namespace

Tela::Tela(QObject *parent)
    : QObject(parent)
{
}

Tela *Tela::instancia()
{
    static Tela *unica = new Tela(nullptr);
    return unica;
}

Tela *Tela::create(QQmlEngine *, QJSEngine *)
{
    auto *t = instancia();
    QJSEngine::setObjectOwnership(t, QJSEngine::CppOwnership);
    return t;
}

void Tela::desligar()
{
    if (!m_ligada)
        return;
    m_ligada = false;
    definirDpms(false);
    emit ligadaChanged();
}

void Tela::ligar()
{
    if (m_ligada)
        return;
    m_ligada = true;
    definirDpms(true);
    emit ligadaChanged();
}

bool Tela::definirDpms(bool ligada)
{
    if (QGuiApplication::platformName() != QLatin1String("eglfs"))
        return false;
    bool algum = false;
    for (int fd : descritoresDrmMaster()) {
        drmModeRes *recursos = drmModeGetResources(fd);
        if (!recursos)
            continue;
        for (int i = 0; i < recursos->count_connectors; ++i) {
            drmModeConnector *c = drmModeGetConnector(fd, recursos->connectors[i]);
            if (!c)
                continue;
            if (c->connection == DRM_MODE_CONNECTED) {
                for (int p = 0; p < c->count_props; ++p) {
                    drmModePropertyRes *prop = drmModeGetProperty(fd, c->props[p]);
                    if (prop && qstrcmp(prop->name, "DPMS") == 0) {
                        const int r = drmModeConnectorSetProperty(fd, c->connector_id, prop->prop_id,
                                                                  ligada ? DRM_MODE_DPMS_ON : DRM_MODE_DPMS_OFF);
                        if (r == 0)
                            algum = true;
                        else
                            qCWarning(lcTela) << "DPMS falhou no conector" << c->connector_id << r;
                    }
                    drmModeFreeProperty(prop);
                }
            }
            drmModeFreeConnector(c);
        }
        drmModeFreeResources(recursos);
    }
    qCInfo(lcTela) << (ligada ? "tela ligada" : "tela desligada") << (algum ? "(DPMS)" : "(sem DPMS)");
    return algum;
}
