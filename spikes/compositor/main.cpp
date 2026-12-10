// Compositor spike. Usage on the tty (without X/Wayland):
//   QT_QPA_PLATFORM=eglfs ./lblaunch-spike-compositor
// Then, from another terminal (ssh), open a client:
//   WAYLAND_DISPLAY=wayland-lblaunch QT_QPA_PLATFORM=wayland ./shell/lblaunch
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    // Check mode without looking at the screen: LBLAUNCH_SPIKE_SCREENSHOT=<dir>
    // saves screenshots of the client and of Home on top of it.
    engine.setInitialProperties({{QStringLiteral("captureFolder"),
                                  qEnvironmentVariable("LBLAUNCH_SPIKE_SCREENSHOT")}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Lobby.SpikeCompositor", "Compositor");
    return app.exec();
}
