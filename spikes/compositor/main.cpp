// Spike do compositor. Uso no tty (sem X/Wayland):
//   QT_QPA_PLATFORM=eglfs ./lblaunch-spike-compositor
// Depois, de outro terminal (ssh), abrir um cliente:
//   WAYLAND_DISPLAY=wayland-lblaunch QT_QPA_PLATFORM=wayland ./shell/lblaunch
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    // Modo de verificação sem olhar a tela: LBLAUNCH_SPIKE_SCREENSHOT=<pasta> salva
    // capturas do cliente e da Home por cima dele.
    engine.setInitialProperties({{QStringLiteral("captureFolder"),
                                  qEnvironmentVariable("LBLAUNCH_SPIKE_SCREENSHOT")}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Lobby.SpikeCompositor", "Compositor");
    return app.exec();
}
