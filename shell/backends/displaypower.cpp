#include "displaypower.h"

#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJSEngine>
#include <QLoggingCategory>
#include <xf86drm.h>
#include <xf86drmMode.h>

Q_LOGGING_CATEGORY(lcDisplay, "lblaunch.display")

namespace {
// Descritores abertos por este processo que apontam para /dev/dri/card* e são master.
QList<int> masterDrmDescriptors()
{
    QList<int> fds;
    const QDir dir(QStringLiteral("/proc/self/fd"));
    for (const QString &name : dir.entryList(QDir::Files | QDir::System)) {
        const QString targetItem = QFileInfo(dir.filePath(name)).symLinkTarget();
        if (!targetItem.startsWith(QLatin1String("/dev/dri/card")))
            continue;
        const int fd = name.toInt();
        if (drmIsMaster(fd))
            fds.append(fd);
    }
    return fds;
}
} // namespace

DisplayPower::DisplayPower(QObject *parent)
    : QObject(parent)
{
}

DisplayPower *DisplayPower::instance()
{
    static DisplayPower *single = new DisplayPower(nullptr);
    return single;
}

DisplayPower *DisplayPower::create(QQmlEngine *, QJSEngine *)
{
    auto *t = instance();
    QJSEngine::setObjectOwnership(t, QJSEngine::CppOwnership);
    return t;
}

void DisplayPower::powerOff()
{
    if (!m_isOn)
        return;
    m_isOn = false;
    setDpms(false);
    emit isOnChanged();
}

void DisplayPower::turnOn()
{
    if (m_isOn)
        return;
    m_isOn = true;
    setDpms(true);
    emit isOnChanged();
}

bool DisplayPower::setDpms(bool isOn)
{
    if (QGuiApplication::platformName() != QLatin1String("eglfs"))
        return false;
    bool some = false;
    for (int fd : masterDrmDescriptors()) {
        drmModeRes *drmResources = drmModeGetResources(fd);
        if (!drmResources)
            continue;
        for (int i = 0; i < drmResources->count_connectors; ++i) {
            drmModeConnector *c = drmModeGetConnector(fd, drmResources->connectors[i]);
            if (!c)
                continue;
            if (c->connection == DRM_MODE_CONNECTED) {
                for (int p = 0; p < c->count_props; ++p) {
                    drmModePropertyRes *prop = drmModeGetProperty(fd, c->props[p]);
                    if (prop && qstrcmp(prop->name, "DPMS") == 0) {
                        const int r = drmModeConnectorSetProperty(fd, c->connector_id, prop->prop_id,
                                                                  isOn ? DRM_MODE_DPMS_ON : DRM_MODE_DPMS_OFF);
                        if (r == 0)
                            some = true;
                        else
                            qCWarning(lcDisplay) << "DPMS falhou no conector" << c->connector_id << r;
                    }
                    drmModeFreeProperty(prop);
                }
            }
            drmModeFreeConnector(c);
        }
        drmModeFreeResources(drmResources);
    }
    qCInfo(lcDisplay) << (isOn ? "tela ligada" : "tela desligada") << (some ? "(DPMS)" : "(sem DPMS)");
    return some;
}
