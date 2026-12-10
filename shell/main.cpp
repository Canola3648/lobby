// lblaunch: ponto de entrada da interface.
#include <QDir>
#include <QFile>
#include <QFont>
#include <QStandardPaths>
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

#include "i18n.h"
#include "input/sdlcontrollers.h"
#include "input/input.h"
#include "backends/remotekeyboard.h"

Q_IMPORT_QML_PLUGIN(Lobby_ShellPlugin)

// O projeto se chamava Aspis: na primeira vez, traz a configuração antiga
// (~/.config/Aspis/aspis.ini) para ~/.config/lblaunch/lblaunch.ini.
static void migrateOldConfig()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString newOne = base + QStringLiteral("/lblaunch/lblaunch.ini");
    const QString old = base + QStringLiteral("/Aspis/aspis.ini");
    if (QFile::exists(newOne) || !QFile::exists(old))
        return;
    QDir().mkpath(base + QStringLiteral("/lblaunch"));
    QFile::copy(old, newOne);
}

int main(int argc, char *argv[])
{
    migrateOldConfig();
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("lblaunch"));
    QGuiApplication::setOrganizationName(QStringLiteral("lblaunch"));
    installUiTranslation(app);
    // Fonte de referência do mockup (pacote fonts-inter); sem ela, a padrão do sistema.
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));

    // Entrada antes do QML: o filtro de eventos e os controles já ficam ativos.
    Input *input = Input::instance();
    SdlControllers controllers(input);

    // SIGTERM/SIGINT (fim da sessão): sai pelo caminho normal, para fechar o
    // jogo aberto e limpar o display X11 dele.
    static int signalPipe[2];
    if (::pipe2(signalPipe, O_CLOEXEC | O_NONBLOCK) == 0) {
        auto *notice = new QSocketNotifier(signalPipe[0], QSocketNotifier::Read, &app);
        QObject::connect(notice, &QSocketNotifier::activated, &app, [] { QCoreApplication::quit(); });
        struct sigaction sa {};
        sa.sa_handler = [](int) { const char c = 1; if (::write(signalPipe[1], &c, 1) < 0) {} };
        sigaction(SIGTERM, &sa, nullptr);
        sigaction(SIGINT, &sa, nullptr);
    }

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Lobby.Shell", "Main");
    // O navegador pede texto ao shell (teclado virtual) pelo D-Bus da sessão.
    if (!RemoteKeyboard::instance()->registerItem())
        qWarning("remote keyboard: session D-Bus unavailable");

    // Desenvolvimento: LBLAUNCH_TEST_HOME=<ms> aperta o botão Home sozinho (testa o modo repouso).
    if (const int ms = qEnvironmentVariableIntValue("LBLAUNCH_TEST_HOME"); ms > 0)
        QTimer::singleShot(ms, input, [input] { input->trigger(Input::Home); });

    // Desenvolvimento: LBLAUNCH_SCRIPT="8000:Home,9000:AcaoX,..." dispara ações
    // (nomes do enum Entrada::Acao) nos tempos dados, em ms desde o início.
    for (const QString &step : qEnvironmentVariable("LBLAUNCH_SCRIPT").split(u',', Qt::SkipEmptyParts)) {
        const QStringList p = step.split(u':');
        bool ok = false;
        const int value = QMetaEnum::fromType<Input::Action>().keyToValue(p.value(1).toLatin1().constData(), &ok);
        if (ok)
            QTimer::singleShot(p.value(0).toInt(), input, [input, value] { input->trigger(Input::Action(value)); });
    }

    // Desenvolvimento: LBLAUNCH_SCREENSHOT=<arquivo.png> salva a tela após 3 s (ou LBLAUNCH_SCREENSHOT_MS).
    if (const QString capture = qEnvironmentVariable("LBLAUNCH_SCREENSHOT"); !capture.isEmpty()) {
        const int ms = qEnvironmentVariableIntValue("LBLAUNCH_SCREENSHOT_MS");
        QTimer::singleShot(ms > 0 ? ms : 3000, &app, [&engine, capture] {
            if (auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0)))
                win->grabWindow().save(capture);
        });
    }

    return app.exec();
}
