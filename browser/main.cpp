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

#include "blocker.h"
#include "i18n.h"
#include "controller.h"
#include "favorites.h"

int main(int argc, char *argv[])
{
    QCoreApplication::setOrganizationName(QStringLiteral("lblaunch"));
    QCoreApplication::setApplicationName(QStringLiteral("lblaunch-browser"));
    // "Limpar dados de navegação" reabre o navegador: apaga antes do QtWebEngine abrir os arquivos.
    NavigationData::clearIfRequested();
    // Tela cheia no compositor do shell: sem a moldura (barra de título) do Qt.
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    QtWebEngineQuick::initialize();
    QGuiApplication app(argc, argv);
    installUiTranslation(app);
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));
    QGuiApplication::setDesktopFileName(QStringLiteral("lblaunch-browser"));

    Controller controller;
    ShellKeyboard keyboard;
    Blocker blocker;
    Favorites favorites;
    NavigationData savedData;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("controller"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("shellKeyboard"), &keyboard);
    engine.rootContext()->setContextProperty(QStringLiteral("blocker"), &blocker);
    engine.rootContext()->setContextProperty(QStringLiteral("favorites"), &favorites);
    engine.rootContext()->setContextProperty(QStringLiteral("navigationData"), &savedData);
    const QStringList args = app.arguments();
    // Aviso deixado antes de reabrir (ex.: dados apagados).
    QSettings config(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("lblaunch"), QStringLiteral("lblaunch-browser"));
    const QString notice = config.value(QStringLiteral("browser/noticeOnOpen")).toString();
    config.remove(QStringLiteral("browser/noticeOnOpen"));
    engine.setInitialProperties({ { QStringLiteral("initialAddress"), args.size() > 1 ? args.at(1) : QString() },
                                  { QStringLiteral("initialNotice"), notice } });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Lobby.Browser", "Browser");
    auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
    if (!win)
        return 1;
    if (auto *profile = win->findChild<QQuickWebEngineProfile *>(QStringLiteral("profile")))
        profile->setUrlRequestInterceptor(&blocker);
    else
        qWarning("lblaunch-browser: profile not found, ad blocking disabled");
    controller.setWindow(win);
    controller.script(qEnvironmentVariable("LBLAUNCH_NAV_SCRIPT"));
    qunsetenv("LBLAUNCH_NAV_SCRIPT"); // não repete ao reabrir (limpar dados)
    return app.exec();
}
