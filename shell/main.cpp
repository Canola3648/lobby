// lblaunch: entry point of the interface.
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSettings>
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

// The project used to be called Aspis: the first time, brings the old settings
// (~/.config/Aspis/aspis.ini) over to ~/.config/lblaunch/lblaunch.ini.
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

// Until December 2026 the settings keys, values and data files had Portuguese
// names. Renames them once to the English names, keeping what the user chose.
static void migratePortugueseNames()
{
    const QString config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                           + QStringLiteral("/lblaunch/lblaunch.ini");
    if (QFile::exists(config)) {
        QSettings s(config, QSettings::IniFormat);
        // Groups whose keys are ids (games, channels): only the group changes.
        const QList<std::pair<const char *, const char *>> groups = {
            { "biblioteca/uso", "library/lastUsed" },
            { "biblioteca/tempo", "library/playtime" },
            { "biblioteca/gamescope", "library/gamescope" },
            { "novidades/seguindo", "news/following" },
        };
        const auto move = [&s](const QString &a, const QString &b) {
            if (!s.contains(b))
                s.setValue(b, s.value(a));
            s.remove(a);
        };
        for (const auto &[from, to] : groups) {
            s.beginGroup(QString::fromLatin1(from));
            const QStringList keys = s.allKeys();
            s.endGroup();
            for (const QString &k : keys)
                move(QString::fromLatin1(from) + u'/' + k, QString::fromLatin1(to) + u'/' + k);
        }
        // Keys of the user profile and of News.
        const QList<std::pair<const char *, const char *>> keys = {
            { "perfil/apelido", "profile/nickname" },
            { "perfil/cor", "profile/color" },
            { "perfil/desenho", "profile/drawing" },
            { "perfil/idUsuario", "profile/userId" },
            { "perfil/idAspis", "profile/aspisId" },
            { "perfil/idDaChave", "profile/keyId" },
            { "primeiroBoot/concluido", "firstBoot/done" },
            { "novidades/vistoEm", "news/seenAt" },
        };
        for (const auto &[from, to] : keys)
            if (s.contains(QString::fromLatin1(from)))
                move(QString::fromLatin1(from), QString::fromLatin1(to));
        // Lobby preferences (Settings): "preferencias/<key>" becomes "preferences/<key>".
        const QHash<QString, QString> preferences = {
            { QStringLiteral("tema"), QStringLiteral("theme") },
            { QStringLiteral("aviao"), QStringLiteral("airplane") },
            { QStringLiteral("bloqueio/noRepouso"), QStringLiteral("lock/onSleep") },
            { QStringLiteral("repouso/automatico"), QStringLiteral("sleep/automatic") },
            { QStringLiteral("repouso/duranteConteudo"), QStringLiteral("sleep/duringMedia") },
            { QStringLiteral("repouso/carregador"), QStringLiteral("sleep/charger") },
            { QStringLiteral("brilho/software"), QStringLiteral("brightness/software") },
            { QStringLiteral("notificacoes/downloads"), QStringLiteral("notifications/downloads") },
            { QStringLiteral("notificacoes/amigos"), QStringLiteral("notifications/friends") },
            { QStringLiteral("notificacoes/online"), QStringLiteral("notifications/online") },
            { QStringLiteral("notificacoes/som"), QStringLiteral("notifications/sound") },
            { QStringLiteral("perfil/historicoVisivel"), QStringLiteral("profile/historyVisible") },
            { QStringLiteral("perfil/onlineVisivel"), QStringLiteral("profile/onlineVisible") },
            { QStringLiteral("perfil/notifSolicitacoes"), QStringLiteral("profile/notifyRequests") },
            { QStringLiteral("perfil/notifOnline"), QStringLiteral("profile/notifyOnline") },
            { QStringLiteral("perfil/notifConvites"), QStringLiteral("profile/notifyInvites") },
            { QStringLiteral("perfil/notifVoz"), QStringLiteral("profile/notifyVoice") },
            { QStringLiteral("perfil/receberSolicitacoes"), QStringLiteral("profile/receiveRequests") },
            { QStringLiteral("controles/vibracao"), QStringLiteral("controllers/vibration") },
            { QStringLiteral("controles/layout"), QStringLiteral("controllers/layout") },
            { QStringLiteral("sistema/bateriaPorcentagem"), QStringLiteral("system/batteryPercent") },
            { QStringLiteral("captura/gravarVideo"), QStringLiteral("capture/recordVideo") },
        };
        s.beginGroup(QStringLiteral("preferencias"));
        const QStringList old = s.allKeys();
        s.endGroup();
        for (const QString &k : old)
            move(QStringLiteral("preferencias/") + k, QStringLiteral("preferences/") + preferences.value(k, k));
        // Values that were Portuguese words.
        const QHash<QString, QString> values = {
            { QStringLiteral("claro"), QStringLiteral("light") }, { QStringLiteral("escuro"), QStringLiteral("dark") },
            { QStringLiteral("letra"), QStringLiteral("letter") }, { QStringLiteral("escudo"), QStringLiteral("shield") },
            { QStringLiteral("estrela"), QStringLiteral("star") }, { QStringLiteral("raio"), QStringLiteral("bolt") },
            { QStringLiteral("coracao"), QStringLiteral("heart") }, { QStringLiteral("controle"), QStringLiteral("controller") },
            { QStringLiteral("Todos os usuários"), QStringLiteral("all") }, { QStringLiteral("Amigos"), QStringLiteral("friends") },
            { QStringLiteral("Todos os amigos"), QStringLiteral("friends") }, { QStringLiteral("Melhores amigos"), QStringLiteral("best") },
            { QStringLiteral("Nenhum"), QStringLiteral("nobody") },
        };
        for (const char *k : { "preferences/theme", "profile/drawing", "preferences/profile/historyVisible",
                                "preferences/profile/onlineVisible" }) {
            const QString key = QString::fromLatin1(k);
            const QString v = s.value(key).toString();
            if (values.contains(v))
                s.setValue(key, values.value(v));
        }
    }

    // Data and cache files.
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/lblaunch");
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/lblaunch");
    const QList<std::pair<QString, QString>> files = {
        { data + QStringLiteral("/online/chave-do-cofre"), data + QStringLiteral("/online/vault-key") },
        { data + QStringLiteral("/online/perfil"), data + QStringLiteral("/online/profile") },
        { cache + QStringLiteral("/novidades"), cache + QStringLiteral("/news") },
        { cache + QStringLiteral("/miniaturas"), cache + QStringLiteral("/thumbnails") },
    };
    for (const auto &[from, to] : files)
        if (QFileInfo::exists(from) && !QFileInfo::exists(to))
            QDir().rename(from, to);
    const QString lists = cache + QStringLiteral("/navegador");
    if (QFileInfo::exists(lists)) {
        if (!QFileInfo::exists(cache + QStringLiteral("/browser")))
            QDir().mkpath(cache + QStringLiteral("/browser"));
        QDir().rename(lists + QStringLiteral("/listas"), cache + QStringLiteral("/browser/lists"));
        QDir(lists).removeRecursively();
    }
}

int main(int argc, char *argv[])
{
    migrateOldConfig();
    migratePortugueseNames();
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("lblaunch"));
    QGuiApplication::setOrganizationName(QStringLiteral("lblaunch"));
    installUiTranslation(app);
    // Reference font of the mockup (fonts-inter package); without it, the system
    // default.
    QGuiApplication::setFont(QFont(QStringLiteral("Inter")));

    // Input before QML: the event filter and the controllers are already
    // active.
    Input *input = Input::instance();
    SdlControllers controllers(input);

    // SIGTERM/SIGINT (end of session): exits through the normal path, to close
    // the open game and clean up its X11 display.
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
    // The browser asks the shell for text (virtual keyboard) over the session
    // D-Bus.
    if (!RemoteKeyboard::instance()->registerService())
        qWarning("remote keyboard: session D-Bus unavailable");

    // Development: LBLAUNCH_TEST_HOME=<ms> presses the Home button on its own (tests sleep mode).
    if (const int ms = qEnvironmentVariableIntValue("LBLAUNCH_TEST_HOME"); ms > 0)
        QTimer::singleShot(ms, input, [input] { input->trigger(Input::Home); });

    // Development: LBLAUNCH_SCRIPT="8000:Home,9000:ActionX,..." triggers
    // actions (names from the Input::Action enum) at the given times, in ms
    // since the start.
    for (const QString &step : qEnvironmentVariable("LBLAUNCH_SCRIPT").split(u',', Qt::SkipEmptyParts)) {
        const QStringList p = step.split(u':');
        bool ok = false;
        const int value = QMetaEnum::fromType<Input::Action>().keyToValue(p.value(1).toLatin1().constData(), &ok);
        if (ok)
            QTimer::singleShot(p.value(0).toInt(), input, [input, value] { input->trigger(Input::Action(value)); });
    }

    // Development: LBLAUNCH_SCREENSHOT=<file.png> saves the screen after 3 s (or
    // LBLAUNCH_SCREENSHOT_MS).
    if (const QString capture = qEnvironmentVariable("LBLAUNCH_SCREENSHOT"); !capture.isEmpty()) {
        const int ms = qEnvironmentVariableIntValue("LBLAUNCH_SCREENSHOT_MS");
        QTimer::singleShot(ms > 0 ? ms : 3000, &app, [&engine, capture] {
            if (auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0)))
                win->grabWindow().save(capture);
        });
    }

    return app.exec();
}
