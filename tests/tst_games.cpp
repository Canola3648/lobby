// Library (.desktop) and Execution (opening and closing the game).
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QLocalSocket>
#include <QStandardPaths>

#include <csignal>

#include "library.h"
#include "execution.h"
#include "gallery.h"

class TstGames : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Throwaway settings (the order of use is in lblaunch.ini).
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toUtf8());
    }

    void readDesktop()
    {
        const QByteArray d = "[Desktop Entry]\nType=Application\nName=Tux Kart\nName[pt_BR]=Corrida do Tux\n"
                             "Exec=tuxkart --fullscreen %U\nIcon=tuxkart\nCategories=Game;ArcadeGame;\n"
                             "[Desktop Action Janela]\nName=Outra\nExec=errado\n";
        const DesktopInput e = Library::readDesktop(d, QStringLiteral("tuxkart"));
        QVERIFY(e.valid);
        QCOMPARE(e.name, QStringLiteral("Corrida do Tux"));
        QCOMPARE(e.command, QStringList({ QStringLiteral("tuxkart"), QStringLiteral("--fullscreen") }));
        QCOMPARE(e.icon, QStringLiteral("tuxkart"));
        QVERIFY(Library::isGame(e));
    }

    void desktopHiddenOrNoGame()
    {
        QVERIFY(!Library::readDesktop("[Desktop Entry]\nType=Application\nName=X\nExec=x\nNoDisplay=true\n", "x").valid);
        QVERIFY(!Library::readDesktop("[Desktop Entry]\nType=Application\nName=X\nExec=x\nTerminal=true\n", "x").valid);
        QVERIFY(!Library::readDesktop("[Desktop Entry]\nType=Link\nName=X\nURL=http://a\n", "x").valid);
        const DesktopInput editor = Library::readDesktop("[Desktop Entry]\nType=Application\nName=Ed\nExec=ed\nCategories=Utility;\n", "ed");
        QVERIFY(editor.valid);
        QVERIFY(!Library::isGame(editor));
    }

    void clearCommand()
    {
        QCOMPARE(Library::clearCommand(QStringLiteral("\"/opt/my game/run\" -x %f %%")),
                 QStringList({ QStringLiteral("/opt/my game/run"), QStringLiteral("-x"), QStringLiteral("%") }));
        QCOMPARE(Library::clearCommand(QStringLiteral("steam steam://rungameid/123")),
                 QStringList({ QStringLiteral("steam"), QStringLiteral("steam://rungameid/123") }));
    }

    void librarySortsByUse()
    {
        QTemporaryDir savedData;
        QDir(savedData.path()).mkpath(QStringLiteral("applications"));
        auto write = [&](const QString &id, const QString &name) {
            QFile f(savedData.path() + QStringLiteral("/applications/") + id + QStringLiteral(".desktop"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nExec=true\nCategories=Game;\n").arg(name).toUtf8());
        };
        write(QStringLiteral("a"), QStringLiteral("Alfa"));
        write(QStringLiteral("b"), QStringLiteral("Beta"));
        Library b({ savedData.path() }, nullptr);
        b.refresh();
        QCOMPARE(b.games().size(), 2);
        QCOMPARE(b.games().at(0).toMap().value("name").toString(), QStringLiteral("Alfa"));
        b.markUsed(QStringLiteral("b"));
        QCOMPARE(b.games().at(0).toMap().value("id").toString(), QStringLiteral("b"));
        QCOMPARE(b.command(QStringLiteral("a")), QStringList{ QStringLiteral("true") });
    }

    void gameEnvironment()
    {
        QProcessEnvironment base;
        base.insert(QStringLiteral("DISPLAY"), QStringLiteral(":0"));
        base.insert(QStringLiteral("QT_QUICK_BACKEND"), QStringLiteral("software"));
        const auto env = Execution::environment(base, QStringLiteral("wayland-lblaunch"), QString());
        QCOMPARE(env.value(QStringLiteral("WAYLAND_DISPLAY")), QStringLiteral("wayland-lblaunch"));
        QVERIFY(!env.contains(QStringLiteral("DISPLAY")));   // no Xwayland: no X11
        QVERIFY(!env.contains(QStringLiteral("QT_QUICK_BACKEND")));
        QCOMPARE(env.value(QStringLiteral("SDL_VIDEODRIVER")), QStringLiteral("wayland,x11"));
        QCOMPARE(Execution::environment(base, QStringLiteral("w"), QStringLiteral(":3")).value(QStringLiteral("DISPLAY")), QStringLiteral(":3"));
    }

    // Open, recognize the game processes and close the whole group.
    void openAndClose()
    {
        Execution ex(nullptr);
        QSignalSpy ended(&ex, &Execution::ended);
        // A "game" that opens a child: closing has to take both.
        QVERIFY(ex.startCommand(QStringLiteral("test"), QStringLiteral("Teste"),
                                  { QStringLiteral("sh"), QStringLiteral("-c"), QStringLiteral("sleep 30 & wait") }));
        QVERIFY(ex.isRunning());
        QCOMPARE(ex.activeName(), QStringLiteral("Teste"));
        // Only one at a time.
        QVERIFY(!ex.startCommand(QStringLiteral("other"), QStringLiteral("Other"), { QStringLiteral("true") }));
        QTest::qWait(200);
        QVERIFY(ex.gamePid(getpid()) == false);
        ex.close();
        QTRY_COMPARE_WITH_TIMEOUT(ended.count(), 1, 3000);
        QVERIFY(!ex.isRunning());
        QCOMPARE(ended.at(0).at(0).toString(), QStringLiteral("test"));
    }

    // Xwayland only starts when an X11 client connects.
    void xwaylandOnDemand()
    {
        if (QStandardPaths::findExecutable(QStringLiteral("Xwayland")).isEmpty())
            QSKIP("Xwayland not installed");
        Execution ex(nullptr);
        ex.setSocketWayland(QStringLiteral("wayland-inexistente-teste"));
        QVERIFY(ex.startCommand(QStringLiteral("t"), QStringLiteral("T"), { QStringLiteral("sleep"), QStringLiteral("30") }));
        const int n = ex.displayX();
        QVERIFY(n >= 0);
        const QString path = QStringLiteral("/tmp/.X11-unix/X%1").arg(n);
        QVERIFY(QFile::exists(path));
        QVERIFY(QFile::exists(QStringLiteral("/tmp/.X%1-lock").arg(n)));
        QTest::qWait(100);
        QVERIFY(!ex.xwaylandRunning());
        // An "X11 client" connects: now Xwayland is started.
        QLocalSocket client;
        client.connectToServer(path);
        QVERIFY(client.waitForConnected(1000));
        QTRY_VERIFY_WITH_TIMEOUT(ex.xwaylandRunning(), 2000);
        QSignalSpy ended(&ex, &Execution::ended);
        ex.close();
        QTRY_COMPARE_WITH_TIMEOUT(ended.count(), 1, 3000);
        // Display cleaned up on close.
        QVERIFY(!QFile::exists(path));
        QVERIFY(!QFile::exists(QStringLiteral("/tmp/.X%1-lock").arg(n)));
    }

    void details()
    {
        QCOMPARE(Library::readPolicy(QStringLiteral("supertux:\n  Instalado: 0.6.3-3\n  Candidato: 0.6.3-4\n  Tabela de versão:\n")),
                 qMakePair(QStringLiteral("0.6.3-3"), QStringLiteral("0.6.3-4")));
        QCOMPARE(Library::readPolicy(QStringLiteral("x:\n  Installed: (none)\n  Candidate: 1.0\n")).second, QStringLiteral("1.0"));
        QTemporaryDir homeDir;
        QDir(homeDir.path()).mkpath(QStringLiteral(".local/share/supertux2"));
        QCOMPARE(Library::dataFolder(QStringLiteral("supertux"), { QStringLiteral("/usr/games/supertux2") }, homeDir.path()),
                 homeDir.path() + QStringLiteral("/.local/share/supertux2"));
        QVERIFY(Library::dataFolder(QStringLiteral("nada"), { QStringLiteral("nada") }, homeDir.path()).isEmpty());
    }

    void gameHistory()
    {
        QTemporaryDir folder;
        QDir(folder.path()).mkpath(QStringLiteral("applications"));
        for (const auto &id : { QStringLiteral("h1"), QStringLiteral("h2") }) {
            QFile f(folder.path() + QStringLiteral("/applications/") + id + QStringLiteral(".desktop"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nExec=true\nCategories=Game;\n").arg(id).toUtf8());
        }
        Library b({ folder.path() }, nullptr);
        b.refresh();
        b.deleteHistory();
        QVERIFY(b.history().isEmpty());
        QSignalSpy changed(&b, &Library::historyChanged);
        b.registerTime(QStringLiteral("h1"), 0);   // zero does not count
        QCOMPARE(changed.count(), 0);
        b.registerTime(QStringLiteral("h1"), 90);
        b.registerTime(QStringLiteral("h1"), 30);
        QCOMPARE(changed.count(), 2);
        const QVariantList h = b.history();
        QCOMPARE(h.size(), 1);
        QCOMPARE(h.at(0).toMap().value("id").toString(), QStringLiteral("h1"));
        QCOMPARE(h.at(0).toMap().value("seconds").toLongLong(), 120);
        b.deleteHistory();
        QVERIFY(b.history().isEmpty());
    }

    void captureOrigin()
    {
        QCOMPARE(Gallery::fileOrigin(QStringLiteral("/x/supertux2_2026-12-08_15-46-28-707.png")), QStringLiteral("supertux2"));
        QCOMPARE(Gallery::fileOrigin(QStringLiteral("Lobby_2026-12-08_15-46-28.png")), QStringLiteral("Lobby"));
        QVERIFY(Gallery::fileOrigin(QStringLiteral("ferias.jpg")).isEmpty());
        QVERIFY(Gallery::isImage(QStringLiteral("a.JPG")));
        QVERIFY(Gallery::isVideo(QStringLiteral("a.mp4")));
        QVERIFY(!Gallery::isImage(QStringLiteral("a.txt")));
    }

    void missingCommand()
    {
        Execution ex(nullptr);
        QSignalSpy failed(&ex, &Execution::failed);
        QVERIFY(ex.startCommand(QStringLiteral("x"), QStringLiteral("Nada"), { QStringLiteral("/nao/existe/game") }));
        QTRY_COMPARE_WITH_TIMEOUT(failed.count(), 1, 2000);
        QVERIFY(!ex.isRunning());
    }

private:
    QTemporaryDir m_config;
};

QTEST_MAIN(TstGames)
#include "tst_games.moc"
