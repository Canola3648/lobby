// aspis-shell: ponto de entrada da interface.
#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QtQml/QQmlExtensionPlugin>

#include "input/controlessdl.h"
#include "input/entrada.h"

Q_IMPORT_QML_PLUGIN(Aspis_ShellPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("aspis-shell"));
    QGuiApplication::setOrganizationName(QStringLiteral("Aspis"));
    // Fonte de referência do mockup (pacote fonts-inter); sem ela, a padrão do sistema.
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));

    // Entrada antes do QML: o filtro de eventos e os controles já ficam ativos.
    Entrada *entrada = Entrada::instancia();
    ControlesSdl controles(entrada);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Aspis.Shell", "Main");

    // Desenvolvimento: ASPIS_TESTE_HOME=<ms> aperta o botão Home sozinho (testa o modo repouso).
    if (const int ms = qEnvironmentVariableIntValue("ASPIS_TESTE_HOME"); ms > 0)
        QTimer::singleShot(ms, entrada, [entrada] { entrada->acionar(Entrada::Home); });

    // Desenvolvimento: ASPIS_CAPTURA=<arquivo.png> salva a tela após 3 s (ou ASPIS_CAPTURA_MS).
    if (const QString captura = qEnvironmentVariable("ASPIS_CAPTURA"); !captura.isEmpty()) {
        const int ms = qEnvironmentVariableIntValue("ASPIS_CAPTURA_MS");
        QTimer::singleShot(ms > 0 ? ms : 3000, &app, [&engine, captura] {
            if (auto *janela = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0)))
                janela->grabWindow().save(captura);
        });
    }

    return app.exec();
}
