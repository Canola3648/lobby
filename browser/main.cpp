// lblaunch-browser: navegador do Lobby em processo próprio (QtWebEngine). O
// shell abre como um software, na camada do jogo; o botão Home volta ao shell.
// Uso: lblaunch-browser [endereço]
#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>

#include "controle.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("lblaunch"));
    QCoreApplication::setApplicationName(QStringLiteral("lblaunch-browser"));
    // Tela cheia no compositor do shell: sem a moldura (barra de título) do Qt.
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));
    QGuiApplication::setDesktopFileName(QStringLiteral("lblaunch-browser"));

    Controle controle;
    TecladoShell teclado;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controle"), &controle);
    engine.rootContext()->setContextProperty(QStringLiteral("tecladoShell"), &teclado);
    const QStringList args = app.arguments();
    engine.setInitialProperties({ { QStringLiteral("enderecoInicial"), args.size() > 1 ? args.at(1) : QString() } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Lobby.Navegador", "Navegador");
    auto *janela = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!janela)
        return 1;
    controle.setJanela(janela);
    controle.roteiro(qEnvironmentVariable("LBLAUNCH_NAV_ROTEIRO"));
    return app.exec();
}
