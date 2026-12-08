// aspis-browser: navegador do Aspis em processo próprio (QtWebEngine). O
// shell abre como um software, na camada do jogo; o botão Home volta ao shell.
// Uso: aspis-browser [endereço]
#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>

#include "controle.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("Aspis"));
    QCoreApplication::setApplicationName(QStringLiteral("aspis-browser"));
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));
    QGuiApplication::setDesktopFileName(QStringLiteral("aspis-browser"));

    Controle controle;
    TecladoShell teclado;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controle"), &controle);
    engine.rootContext()->setContextProperty(QStringLiteral("tecladoShell"), &teclado);
    const QStringList args = app.arguments();
    engine.setInitialProperties({ { QStringLiteral("enderecoInicial"), args.size() > 1 ? args.at(1) : QString() } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Aspis.Navegador", "Navegador");
    auto *janela = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!janela)
        return 1;
    controle.setJanela(janela);
    return app.exec();
}
