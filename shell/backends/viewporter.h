// wp_viewporter for the games compositor. QtWaylandCompositor has the extension
// in C++, but does not export it to QML in this version: this type declares it
// like the other extensions (child of WaylandCompositor in QML). SDL games that
// change resolution in full screen use the viewporter to ask for the smaller
// image to be shown at the screen size.
#pragma once

#include <QQmlParserStatus>
#include <QtQml/qqmlregistration.h>
#include <QtWaylandCompositor/QWaylandViewporter>

class Viewporter : public QWaylandViewporter, public QQmlParserStatus
{
    Q_OBJECT
    QML_ELEMENT
    Q_INTERFACES(QQmlParserStatus)
public:
    using QWaylandViewporter::QWaylandViewporter;
    void classBegin() override {}
    void componentComplete() override
    {
        if (!isInitialized())
            initialize();
    }
};
