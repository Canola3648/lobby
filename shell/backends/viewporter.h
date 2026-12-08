// wp_viewporter para o compositor dos jogos. O QtWaylandCompositor tem a
// extensão em C++, mas não a exporta para o QML nesta versão: este tipo a
// declara como as outras extensões (filho do WaylandCompositor no QML).
// Jogos SDL que trocam de resolução em tela cheia usam o viewporter para
// pedir que a imagem menor seja mostrada no tamanho da tela.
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
