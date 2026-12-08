// aspis-shell: ponto de entrada da interface.
#include <QFont>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QMetaEnum>
#include <QSocketNotifier>
#include <QTimer>

#include <csignal>
#include <fcntl.h>
#include <unistd.h>
#include <QtQml/QQmlExtensionPlugin>

#include "input/controlessdl.h"
#include "input/entrada.h"
#include "backends/tecladoremoto.h"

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

    // SIGTERM/SIGINT (fim da sessão): sai pelo caminho normal, para fechar o
    // jogo aberto e limpar o display X11 dele.
    static int sinalPipe[2];
    if (::pipe2(sinalPipe, O_CLOEXEC | O_NONBLOCK) == 0) {
        auto *aviso = new QSocketNotifier(sinalPipe[0], QSocketNotifier::Read, &app);
        QObject::connect(aviso, &QSocketNotifier::activated, &app, [] { QCoreApplication::quit(); });
        struct sigaction sa {};
        sa.sa_handler = [](int) { const char c = 1; if (::write(sinalPipe[1], &c, 1) < 0) {} };
        sigaction(SIGTERM, &sa, nullptr);
        sigaction(SIGINT, &sa, nullptr);
    }

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Aspis.Shell", "Main");
    // O navegador pede texto ao shell (teclado virtual) pelo D-Bus da sessão.
    if (!TecladoRemoto::instancia()->registrar())
        qWarning("teclado remoto: D-Bus da sessão indisponível");

    // Desenvolvimento: ASPIS_TESTE_HOME=<ms> aperta o botão Home sozinho (testa o modo repouso).
    if (const int ms = qEnvironmentVariableIntValue("ASPIS_TESTE_HOME"); ms > 0)
        QTimer::singleShot(ms, entrada, [entrada] { entrada->acionar(Entrada::Home); });

    // Desenvolvimento: ASPIS_ROTEIRO="8000:Home,9000:AcaoX,..." dispara ações
    // (nomes do enum Entrada::Acao) nos tempos dados, em ms desde o início.
    for (const QString &passo : qEnvironmentVariable("ASPIS_ROTEIRO").split(u',', Qt::SkipEmptyParts)) {
        const QStringList p = passo.split(u':');
        bool ok = false;
        const int valor = QMetaEnum::fromType<Entrada::Acao>().keyToValue(p.value(1).toLatin1().constData(), &ok);
        if (ok)
            QTimer::singleShot(p.value(0).toInt(), entrada, [entrada, valor] { entrada->acionar(Entrada::Acao(valor)); });
    }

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
