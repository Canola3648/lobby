// Spike do compositor. Uso no tty (sem X/Wayland):
//   QT_QPA_PLATFORM=eglfs ./aspis-spike-compositor
// Depois, de outro terminal (ssh), abrir um cliente:
//   WAYLAND_DISPLAY=wayland-aspis QT_QPA_PLATFORM=wayland ./shell/aspis-shell
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    // Modo de verificação sem olhar a tela: ASPIS_SPIKE_CAPTURA=<pasta> salva
    // capturas do cliente e da Home por cima dele.
    engine.setInitialProperties({{QStringLiteral("pastaCaptura"),
                                  qEnvironmentVariable("ASPIS_SPIKE_CAPTURA")}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Aspis.SpikeCompositor", "Compositor");
    return app.exec();
}
