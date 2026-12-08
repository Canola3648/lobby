// Regras de entrada: confirmar/voltar por família, glifos e prioridade do controle.
#include <QSignalSpy>
#include <QTest>
#include <QCursor>
#include <QGuiApplication>
#include <QWindow>

#include "entrada.h"

class TstEntrada : public QObject
{
    Q_OBJECT

private slots:
    void confirmarPorFamilia_data()
    {
        QTest::addColumn<Entrada::Dispositivo>("familia");
        QTest::addColumn<Entrada::Layout>("layout");
        QTest::addColumn<Entrada::Botao>("confirma");
        QTest::addColumn<Entrada::Botao>("volta");
        QTest::newRow("nintendo") << Entrada::Nintendo << Entrada::LayoutAuto << Entrada::FaceDireita << Entrada::FaceBaixo;
        QTest::newRow("xbox") << Entrada::Xbox << Entrada::LayoutAuto << Entrada::FaceBaixo << Entrada::FaceDireita;
        QTest::newRow("playstation") << Entrada::PlayStation << Entrada::LayoutAuto << Entrada::FaceBaixo << Entrada::FaceDireita;
        QTest::newRow("generico") << Entrada::Generico << Entrada::LayoutAuto << Entrada::FaceBaixo << Entrada::FaceDireita;
        QTest::newRow("xbox forçado à direita") << Entrada::Xbox << Entrada::ConfirmaADireita << Entrada::FaceDireita << Entrada::FaceBaixo;
        QTest::newRow("nintendo forçado embaixo") << Entrada::Nintendo << Entrada::ConfirmaEmBaixo << Entrada::FaceBaixo << Entrada::FaceDireita;
    }
    void confirmarPorFamilia()
    {
        QFETCH(Entrada::Dispositivo, familia);
        QFETCH(Entrada::Layout, layout);
        QFETCH(Entrada::Botao, confirma);
        QFETCH(Entrada::Botao, volta);
        QCOMPARE(Entrada::acaoDoBotao(familia, confirma, layout), Entrada::Confirmar);
        QCOMPARE(Entrada::acaoDoBotao(familia, volta, layout), Entrada::Voltar);
        // X e Y seguem a posição (cima e esquerda) em qualquer layout.
        QCOMPARE(Entrada::acaoDoBotao(familia, Entrada::FaceCima, layout), Entrada::AcaoX);
        QCOMPARE(Entrada::acaoDoBotao(familia, Entrada::FaceEsquerda, layout), Entrada::AcaoY);
    }

    void glifos_data()
    {
        QTest::addColumn<Entrada::Dispositivo>("dispositivo");
        QTest::addColumn<Entrada::Layout>("layout");
        QTest::addColumn<QStringList>("esperado"); // Confirmar, Voltar, X, Y, Mais
        QTest::newRow("xbox") << Entrada::Xbox << Entrada::LayoutAuto << QStringList{"A", "B", "Y", "X", "≡"};
        QTest::newRow("playstation") << Entrada::PlayStation << Entrada::LayoutAuto << QStringList{"✕", "○", "△", "□", "OPT"};
        QTest::newRow("nintendo") << Entrada::Nintendo << Entrada::LayoutAuto << QStringList{"A", "B", "X", "Y", "+"};
        QTest::newRow("teclado") << Entrada::Teclado << Entrada::LayoutAuto << QStringList{"Enter", "Esc", "F1", "F2", "F3"};
        QTest::newRow("xbox forçado à direita") << Entrada::Xbox << Entrada::ConfirmaADireita << QStringList{"B", "A", "Y", "X", "≡"};
    }
    void glifos()
    {
        QFETCH(Entrada::Dispositivo, dispositivo);
        QFETCH(Entrada::Layout, layout);
        QFETCH(QStringList, esperado);
        const QList<Entrada::Acao> acoes{Entrada::Confirmar, Entrada::Voltar, Entrada::AcaoX, Entrada::AcaoY, Entrada::Mais};
        for (int i = 0; i < acoes.size(); ++i)
            QCOMPARE(Entrada::glifo(dispositivo, acoes[i], layout), esperado[i]);
    }

    void controleTemPrioridade()
    {
        Entrada e(nullptr);
        QSignalSpy mudou(&e, &Entrada::dispositivoChanged);
        QCOMPARE(e.dispositivo(), Entrada::Teclado);

        e.conectarControle(1, Entrada::PlayStation);
        QCOMPARE(e.dispositivo(), Entrada::PlayStation);
        QCOMPARE(e.glifos().value("A").toString(), QStringLiteral("✕"));

        e.conectarControle(2, Entrada::Nintendo);
        QCOMPARE(e.dispositivo(), Entrada::Nintendo);

        // O rodapé segue o controle que deu o último comando.
        e.botaoControle(1, Entrada::FaceBaixo, true);
        QCOMPARE(e.dispositivo(), Entrada::PlayStation);
        e.botaoControle(2, Entrada::FaceDireita, true);
        QCOMPARE(e.dispositivo(), Entrada::Nintendo);

        e.desconectarControle(2);
        QCOMPARE(e.dispositivo(), Entrada::PlayStation);
        e.desconectarControle(1);
        QCOMPARE(e.dispositivo(), Entrada::Teclado);
        QVERIFY(mudou.count() >= 5);
    }

    void tecladoNaoTrocaRodapeComControle()
    {
        Entrada e(nullptr);
        QWindow janela;
        qApp->installEventFilter(&e);
        QSignalSpy acoes(&e, &Entrada::acionada);

        e.conectarControle(7, Entrada::Xbox);
        QTest::keyClick(&janela, Qt::Key_Return);
        QCOMPARE(acoes.count(), 1);
        QCOMPARE(acoes.at(0).at(0).value<Entrada::Acao>(), Entrada::Confirmar);
        QCOMPARE(e.dispositivo(), Entrada::Xbox);
        qApp->removeEventFilter(&e);
    }

    void cursorSomeParadoEVoltaAoMexer()
    {
        Entrada e(nullptr);
        e.setTempoEsconderCursor(200);
        QWindow janela;
        janela.resize(200, 200);
        janela.show();
        qApp->installEventFilter(&e);
        QTest::mouseMove(&janela, QPoint(10, 10));
        QVERIFY(e.cursorVisivel());
        QTRY_VERIFY_WITH_TIMEOUT(!e.cursorVisivel(), 1000);
        QCOMPARE(QGuiApplication::overrideCursor()->shape(), Qt::BlankCursor);
        QTest::mouseMove(&janela, QPoint(50, 60));
        QVERIFY(e.cursorVisivel());
        QVERIFY(!QGuiApplication::overrideCursor());
        qApp->removeEventFilter(&e);
    }

    void botaoConformeFamilia()
    {
        Entrada e(nullptr);
        QSignalSpy acoes(&e, &Entrada::acionada);
        e.conectarControle(3, Entrada::Nintendo);
        e.conectarControle(4, Entrada::Xbox);
        e.botaoControle(3, Entrada::FaceDireita, true); // Nintendo: direita confirma
        e.botaoControle(4, Entrada::FaceDireita, true); // Xbox: direita volta
        QCOMPARE(acoes.count(), 2);
        QCOMPARE(acoes.at(0).at(0).value<Entrada::Acao>(), Entrada::Confirmar);
        QCOMPARE(acoes.at(1).at(0).value<Entrada::Acao>(), Entrada::Voltar);
    }

    void segurarDirecaoRepete()
    {
        Entrada e(nullptr);
        QSignalSpy acoes(&e, &Entrada::acionada);
        e.conectarControle(5, Entrada::Xbox);
        e.botaoControle(5, Entrada::DirDireita, true);
        QCOMPARE(acoes.count(), 1);
        QTRY_VERIFY_WITH_TIMEOUT(acoes.count() >= 3, 1000);
        e.botaoControle(5, Entrada::DirDireita, false);
        const int total = acoes.count();
        QTest::qWait(300);
        QCOMPARE(acoes.count(), total);
    }

    // Home: apertar e soltar = Home; segurar = HomeSegurado (menu rápido).
    void homeApertarESegurar()
    {
        Entrada e(nullptr);
        QSignalSpy acoes(&e, &Entrada::acionada);
        e.conectarControle(1, Entrada::Xbox);
        e.botaoControle(1, Entrada::BotaoHome, true);
        QCOMPARE(acoes.count(), 0); // só age ao soltar
        e.botaoControle(1, Entrada::BotaoHome, false);
        QCOMPARE(acoes.count(), 1);
        QCOMPARE(acoes.at(0).at(0).value<Entrada::Acao>(), Entrada::Home);

        acoes.clear();
        e.botaoControle(1, Entrada::BotaoHome, true);
        QTRY_COMPARE_WITH_TIMEOUT(acoes.count(), 1, Entrada::tempoSegurarHomeMs + 500);
        QCOMPARE(acoes.at(0).at(0).value<Entrada::Acao>(), Entrada::HomeSegurado);
        e.botaoControle(1, Entrada::BotaoHome, false);
        QCOMPARE(acoes.count(), 1); // soltar depois de segurar não vira Home
    }

    // Super no teclado segue a mesma regra.
    void superApertarESegurar()
    {
        Entrada e(nullptr);
        QWindow janela;
        janela.resize(100, 100);
        janela.show();
        qApp->installEventFilter(&e);
        QSignalSpy acoes(&e, &Entrada::acionada);
        QTest::keyPress(&janela, Qt::Key_Super_L);
        QTest::keyRelease(&janela, Qt::Key_Super_L);
        QCOMPARE(acoes.count(), 1);
        QCOMPARE(acoes.at(0).at(0).value<Entrada::Acao>(), Entrada::Home);
        qApp->removeEventFilter(&e);
    }

    // Captura: botão dedicado, View + LB (controles sem o botão) e Print Screen,
    // também com o jogo na frente.
    void captura()
    {
        Entrada e(nullptr);
        QWindow janela;
        janela.resize(100, 100);
        janela.show();
        qApp->installEventFilter(&e);
        QSignalSpy acoes(&e, &Entrada::acionada);
        auto ultima = [&]() { return acoes.last().at(0).value<Entrada::Acao>(); };
        e.conectarControle(1, Entrada::Xbox);
        // Apertar e soltar = foto (só age ao soltar).
        e.botaoControle(1, Entrada::BotaoCaptura, true);
        QCOMPARE(acoes.count(), 0);
        e.botaoControle(1, Entrada::BotaoCaptura, false);
        QCOMPARE(ultima(), Entrada::Captura);
        // LB sozinho é L; com View segurado vira captura.
        e.botaoControle(1, Entrada::BotaoL, true);
        QCOMPARE(ultima(), Entrada::L);
        e.botaoControle(1, Entrada::BotaoL, false);
        e.botaoControle(1, Entrada::BotaoMenos, true);
        acoes.clear();
        e.botaoControle(1, Entrada::BotaoL, true);
        QCOMPARE(acoes.count(), 0);
        e.botaoControle(1, Entrada::BotaoL, false);
        QCOMPARE(ultima(), Entrada::Captura);
        e.botaoControle(1, Entrada::BotaoMenos, false);
        e.botaoControle(1, Entrada::BotaoL, true);
        QCOMPARE(ultima(), Entrada::L);
        e.botaoControle(1, Entrada::BotaoL, false);
        // No jogo: os outros botões não chegam, a captura sim.
        e.setModoJogo(true);
        acoes.clear();
        e.botaoControle(1, Entrada::BotaoL, true);
        e.botaoControle(1, Entrada::BotaoL, false);
        QCOMPARE(acoes.count(), 0);
        e.botaoControle(1, Entrada::BotaoCaptura, true);
        e.botaoControle(1, Entrada::BotaoCaptura, false);
        QCOMPARE(acoes.count(), 1);
        QTest::keyClick(&janela, Qt::Key_Print);
        QCOMPARE(acoes.count(), 2);
        QCOMPARE(ultima(), Entrada::Captura);
        qApp->removeEventFilter(&e);
    }

    // Segurar a captura (botão, View + LB ou Print Screen) = vídeo; soltar depois não tira foto.
    void capturaSegurada()
    {
        Entrada e(nullptr);
        QWindow janela;
        janela.resize(100, 100);
        janela.show();
        qApp->installEventFilter(&e);
        QSignalSpy acoes(&e, &Entrada::acionada);
        e.conectarControle(1, Entrada::Xbox);
        e.setModoJogo(true);
        e.botaoControle(1, Entrada::BotaoCaptura, true);
        QTRY_COMPARE_WITH_TIMEOUT(acoes.count(), 1, Entrada::tempoSegurarHomeMs + 500);
        QCOMPARE(acoes.last().at(0).value<Entrada::Acao>(), Entrada::CapturaSegurada);
        e.botaoControle(1, Entrada::BotaoCaptura, false);
        QCOMPARE(acoes.count(), 1);

        e.botaoControle(1, Entrada::BotaoMenos, true);
        e.botaoControle(1, Entrada::BotaoL, true);
        QTRY_COMPARE_WITH_TIMEOUT(acoes.count(), 2, Entrada::tempoSegurarHomeMs + 500);
        QCOMPARE(acoes.last().at(0).value<Entrada::Acao>(), Entrada::CapturaSegurada);
        e.botaoControle(1, Entrada::BotaoL, false);
        e.botaoControle(1, Entrada::BotaoMenos, false);
        QCOMPARE(acoes.count(), 2);

        QTest::keyPress(&janela, Qt::Key_Print);
        QTRY_COMPARE_WITH_TIMEOUT(acoes.count(), 3, Entrada::tempoSegurarHomeMs + 500);
        QCOMPARE(acoes.last().at(0).value<Entrada::Acao>(), Entrada::CapturaSegurada);
        QTest::keyRelease(&janela, Qt::Key_Print);
        QCOMPARE(acoes.count(), 3);
        qApp->removeEventFilter(&e);
    }

    // Com o jogo na frente: teclas e botões vão para o jogo; só o Home fica.
    void modoJogoSoEscutaHome()
    {
        Entrada e(nullptr);
        QWindow janela;
        janela.resize(100, 100);
        janela.show();
        qApp->installEventFilter(&e);
        e.setModoJogo(true);
        QSignalSpy acoes(&e, &Entrada::acionada);
        QSignalSpy atividade(&e, &Entrada::atividade);
        QTest::keyClick(&janela, Qt::Key_Return);
        QTest::keyClick(&janela, Qt::Key_Escape);
        QTest::keyClick(&janela, Qt::Key_Left);
        e.conectarControle(2, Entrada::Xbox);
        e.botaoControle(2, Entrada::FaceBaixo, true);
        e.botaoControle(2, Entrada::FaceBaixo, false);
        QCOMPARE(acoes.count(), 0);
        QVERIFY(atividade.count() > 0); // ainda conta como uso
        e.botaoControle(2, Entrada::BotaoHome, true);
        e.botaoControle(2, Entrada::BotaoHome, false);
        QCOMPARE(acoes.count(), 1);
        QCOMPARE(acoes.at(0).at(0).value<Entrada::Acao>(), Entrada::Home);
        e.setModoJogo(false);
        QTest::keyClick(&janela, Qt::Key_Return);
        QCOMPARE(acoes.count(), 2);
        qApp->removeEventFilter(&e);
    }
};

QTEST_MAIN(TstEntrada)
#include "tst_entrada.moc"
