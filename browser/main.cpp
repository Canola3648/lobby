// lblaunch-browser: navegador do Lobby em processo próprio (QtWebEngine). O
// shell abre como um software, na camada do jogo; o botão Home volta ao shell.
// Uso: lblaunch-browser [endereço]
#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSettings>
#include <QtWebEngineQuick/QQuickWebEngineProfile>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>

#include "bloqueador.h"
#include "controle.h"
#include "favoritos.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("lblaunch"));
    QCoreApplication::setApplicationName(QStringLiteral("lblaunch-browser"));
    // "Limpar dados de navegação" reabre o navegador: apaga antes do QtWebEngine abrir os arquivos.
    DadosNavegacao::limparSePedido();
    // Tela cheia no compositor do shell: sem a moldura (barra de título) do Qt.
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));
    QGuiApplication::setDesktopFileName(QStringLiteral("lblaunch-browser"));

    Controle controle;
    TecladoShell teclado;
    Bloqueador bloqueador;
    Favoritos favoritos;
    DadosNavegacao dados;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controle"), &controle);
    engine.rootContext()->setContextProperty(QStringLiteral("tecladoShell"), &teclado);
    engine.rootContext()->setContextProperty(QStringLiteral("bloqueador"), &bloqueador);
    engine.rootContext()->setContextProperty(QStringLiteral("favoritos"), &favoritos);
    engine.rootContext()->setContextProperty(QStringLiteral("dadosNavegacao"), &dados);
    const QStringList args = app.arguments();
    // Aviso deixado antes de reabrir (ex.: dados apagados).
    QSettings config(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch-browser"));
    const QString aviso = config.value(QStringLiteral("navegador/avisoAoAbrir")).toString();
    config.remove(QStringLiteral("navegador/avisoAoAbrir"));
    engine.setInitialProperties({ { QStringLiteral("enderecoInicial"), args.size() > 1 ? args.at(1) : QString() },
                                  { QStringLiteral("avisoInicial"), aviso } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Lobby.Navegador", "Navegador");
    auto *janela = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!janela)
        return 1;
    if (auto *perfil = janela->findChild<QQuickWebEngineProfile *>(QStringLiteral("perfil")))
        perfil->setUrlRequestInterceptor(&bloqueador);
    else
        qWarning("lblaunch-browser: perfil não encontrado, sem bloqueio de anúncios");
    controle.setJanela(janela);
    controle.roteiro(qEnvironmentVariable("LBLAUNCH_NAV_ROTEIRO"));
    qunsetenv("LBLAUNCH_NAV_ROTEIRO"); // não repete ao reabrir (limpar dados)
    return app.exec();
}
