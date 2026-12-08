// Biblioteca (.desktop) e Execucao (abrir e fechar o jogo).
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QLocalSocket>
#include <QStandardPaths>

#include <csignal>

#include "biblioteca.h"
#include "execucao.h"
#include "galeria.h"

class TstJogos : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // Configuração descartável (ordem de uso fica no lblaunch.ini).
        QVERIFY(m_config.isValid());
        qputenv("XDG_CONFIG_HOME", m_config.path().toUtf8());
    }

    void lerDesktop()
    {
        const QByteArray d = "[Desktop Entry]\nType=Application\nName=Tux Kart\nName[pt_BR]=Corrida do Tux\n"
                             "Exec=tuxkart --fullscreen %U\nIcon=tuxkart\nCategories=Game;ArcadeGame;\n"
                             "[Desktop Action Janela]\nName=Outra\nExec=errado\n";
        const EntradaDesktop e = Biblioteca::lerDesktop(d, QStringLiteral("tuxkart"));
        QVERIFY(e.valida);
        QCOMPARE(e.nome, QStringLiteral("Corrida do Tux"));
        QCOMPARE(e.comando, QStringList({ QStringLiteral("tuxkart"), QStringLiteral("--fullscreen") }));
        QCOMPARE(e.icone, QStringLiteral("tuxkart"));
        QVERIFY(Biblioteca::ehJogo(e));
    }

    void desktopInvisivelOuSemJogo()
    {
        QVERIFY(!Biblioteca::lerDesktop("[Desktop Entry]\nType=Application\nName=X\nExec=x\nNoDisplay=true\n", "x").valida);
        QVERIFY(!Biblioteca::lerDesktop("[Desktop Entry]\nType=Application\nName=X\nExec=x\nTerminal=true\n", "x").valida);
        QVERIFY(!Biblioteca::lerDesktop("[Desktop Entry]\nType=Link\nName=X\nURL=http://a\n", "x").valida);
        const EntradaDesktop editor = Biblioteca::lerDesktop("[Desktop Entry]\nType=Application\nName=Ed\nExec=ed\nCategories=Utility;\n", "ed");
        QVERIFY(editor.valida);
        QVERIFY(!Biblioteca::ehJogo(editor));
    }

    void limparComando()
    {
        QCOMPARE(Biblioteca::limparComando(QStringLiteral("\"/opt/meu jogo/run\" -x %f %%")),
                 QStringList({ QStringLiteral("/opt/meu jogo/run"), QStringLiteral("-x"), QStringLiteral("%") }));
        QCOMPARE(Biblioteca::limparComando(QStringLiteral("steam steam://rungameid/123")),
                 QStringList({ QStringLiteral("steam"), QStringLiteral("steam://rungameid/123") }));
    }

    void bibliotecaOrdenaPorUso()
    {
        QTemporaryDir dados;
        QDir(dados.path()).mkpath(QStringLiteral("applications"));
        auto escrever = [&](const QString &id, const QString &nome) {
            QFile f(dados.path() + QStringLiteral("/applications/") + id + QStringLiteral(".desktop"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nExec=true\nCategories=Game;\n").arg(nome).toUtf8());
        };
        escrever(QStringLiteral("a"), QStringLiteral("Alfa"));
        escrever(QStringLiteral("b"), QStringLiteral("Beta"));
        Biblioteca b({ dados.path() }, nullptr);
        b.atualizar();
        QCOMPARE(b.jogos().size(), 2);
        QCOMPARE(b.jogos().at(0).toMap().value("nome").toString(), QStringLiteral("Alfa"));
        b.marcarUso(QStringLiteral("b"));
        QCOMPARE(b.jogos().at(0).toMap().value("id").toString(), QStringLiteral("b"));
        QCOMPARE(b.comando(QStringLiteral("a")), QStringList{ QStringLiteral("true") });
    }

    void ambienteDoJogo()
    {
        QProcessEnvironment base;
        base.insert(QStringLiteral("DISPLAY"), QStringLiteral(":0"));
        base.insert(QStringLiteral("QT_QUICK_BACKEND"), QStringLiteral("software"));
        const auto env = Execucao::ambiente(base, QStringLiteral("wayland-lblaunch"), QString());
        QCOMPARE(env.value(QStringLiteral("WAYLAND_DISPLAY")), QStringLiteral("wayland-lblaunch"));
        QVERIFY(!env.contains(QStringLiteral("DISPLAY")));   // sem Xwayland: sem X11
        QVERIFY(!env.contains(QStringLiteral("QT_QUICK_BACKEND")));
        QCOMPARE(env.value(QStringLiteral("SDL_VIDEODRIVER")), QStringLiteral("wayland,x11"));
        QCOMPARE(Execucao::ambiente(base, QStringLiteral("w"), QStringLiteral(":3")).value(QStringLiteral("DISPLAY")), QStringLiteral(":3"));
    }

    // Abrir, reconhecer os processos do jogo e fechar o grupo inteiro.
    void abrirEFechar()
    {
        Execucao ex(nullptr);
        QSignalSpy terminou(&ex, &Execucao::terminou);
        // Um "jogo" que abre um filho: fechar tem de levar os dois.
        QVERIFY(ex.iniciarComando(QStringLiteral("teste"), QStringLiteral("Teste"),
                                  { QStringLiteral("sh"), QStringLiteral("-c"), QStringLiteral("sleep 30 & wait") }));
        QVERIFY(ex.rodando());
        QCOMPARE(ex.nomeAtivo(), QStringLiteral("Teste"));
        // Só um por vez.
        QVERIFY(!ex.iniciarComando(QStringLiteral("outro"), QStringLiteral("Outro"), { QStringLiteral("true") }));
        QTest::qWait(200);
        QVERIFY(ex.pidDoJogo(getpid()) == false);
        ex.fechar();
        QTRY_COMPARE_WITH_TIMEOUT(terminou.count(), 1, 3000);
        QVERIFY(!ex.rodando());
        QCOMPARE(terminou.at(0).at(0).toString(), QStringLiteral("teste"));
    }

    // O Xwayland só sobe quando um cliente X11 conecta.
    void xwaylandSobDemanda()
    {
        if (QStandardPaths::findExecutable(QStringLiteral("Xwayland")).isEmpty())
            QSKIP("Xwayland não instalado");
        Execucao ex(nullptr);
        ex.setSocketWayland(QStringLiteral("wayland-inexistente-teste"));
        QVERIFY(ex.iniciarComando(QStringLiteral("t"), QStringLiteral("T"), { QStringLiteral("sleep"), QStringLiteral("30") }));
        const int n = ex.displayX();
        QVERIFY(n >= 0);
        const QString caminho = QStringLiteral("/tmp/.X11-unix/X%1").arg(n);
        QVERIFY(QFile::exists(caminho));
        QVERIFY(QFile::exists(QStringLiteral("/tmp/.X%1-lock").arg(n)));
        QTest::qWait(100);
        QVERIFY(!ex.xwaylandRodando());
        // Um "cliente X11" conecta: agora o Xwayland é iniciado.
        QLocalSocket cliente;
        cliente.connectToServer(caminho);
        QVERIFY(cliente.waitForConnected(1000));
        QTRY_VERIFY_WITH_TIMEOUT(ex.xwaylandRodando(), 2000);
        QSignalSpy terminou(&ex, &Execucao::terminou);
        ex.fechar();
        QTRY_COMPARE_WITH_TIMEOUT(terminou.count(), 1, 3000);
        // Display limpo ao fechar.
        QVERIFY(!QFile::exists(caminho));
        QVERIFY(!QFile::exists(QStringLiteral("/tmp/.X%1-lock").arg(n)));
    }

    void detalhes()
    {
        QCOMPARE(Biblioteca::lerPolicy(QStringLiteral("supertux:\n  Instalado: 0.6.3-3\n  Candidato: 0.6.3-4\n  Tabela de versão:\n")),
                 qMakePair(QStringLiteral("0.6.3-3"), QStringLiteral("0.6.3-4")));
        QCOMPARE(Biblioteca::lerPolicy(QStringLiteral("x:\n  Installed: (none)\n  Candidate: 1.0\n")).second, QStringLiteral("1.0"));
        QTemporaryDir casa;
        QDir(casa.path()).mkpath(QStringLiteral(".local/share/supertux2"));
        QCOMPARE(Biblioteca::pastaDeDados(QStringLiteral("supertux"), { QStringLiteral("/usr/games/supertux2") }, casa.path()),
                 casa.path() + QStringLiteral("/.local/share/supertux2"));
        QVERIFY(Biblioteca::pastaDeDados(QStringLiteral("nada"), { QStringLiteral("nada") }, casa.path()).isEmpty());
    }

    void historicoDeJogo()
    {
        QTemporaryDir pasta;
        QDir(pasta.path()).mkpath(QStringLiteral("applications"));
        for (const auto &id : { QStringLiteral("h1"), QStringLiteral("h2") }) {
            QFile f(pasta.path() + QStringLiteral("/applications/") + id + QStringLiteral(".desktop"));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(QStringLiteral("[Desktop Entry]\nType=Application\nName=%1\nExec=true\nCategories=Game;\n").arg(id).toUtf8());
        }
        Biblioteca b({ pasta.path() }, nullptr);
        b.atualizar();
        b.apagarHistorico();
        QVERIFY(b.historico().isEmpty());
        QSignalSpy mudou(&b, &Biblioteca::historicoChanged);
        b.registrarTempo(QStringLiteral("h1"), 0);   // zero não conta
        QCOMPARE(mudou.count(), 0);
        b.registrarTempo(QStringLiteral("h1"), 90);
        b.registrarTempo(QStringLiteral("h1"), 30);
        QCOMPARE(mudou.count(), 2);
        const QVariantList h = b.historico();
        QCOMPARE(h.size(), 1);
        QCOMPARE(h.at(0).toMap().value("id").toString(), QStringLiteral("h1"));
        QCOMPARE(h.at(0).toMap().value("segundos").toLongLong(), 120);
        b.apagarHistorico();
        QVERIFY(b.historico().isEmpty());
    }

    void origemDaCaptura()
    {
        QCOMPARE(Galeria::origemDoArquivo(QStringLiteral("/x/supertux2_2026-12-08_15-46-28-707.png")), QStringLiteral("supertux2"));
        QCOMPARE(Galeria::origemDoArquivo(QStringLiteral("Lobby_2026-12-08_15-46-28.png")), QStringLiteral("Lobby"));
        QVERIFY(Galeria::origemDoArquivo(QStringLiteral("ferias.jpg")).isEmpty());
        QVERIFY(Galeria::ehImagem(QStringLiteral("a.JPG")));
        QVERIFY(Galeria::ehVideo(QStringLiteral("a.mp4")));
        QVERIFY(!Galeria::ehImagem(QStringLiteral("a.txt")));
    }

    void comandoInexistente()
    {
        Execucao ex(nullptr);
        QSignalSpy falhou(&ex, &Execucao::falhou);
        QVERIFY(ex.iniciarComando(QStringLiteral("x"), QStringLiteral("Nada"), { QStringLiteral("/nao/existe/jogo") }));
        QTRY_COMPARE_WITH_TIMEOUT(falhou.count(), 1, 2000);
        QVERIFY(!ex.rodando());
    }

private:
    QTemporaryDir m_config;
};

QTEST_MAIN(TstJogos)
#include "tst_jogos.moc"
