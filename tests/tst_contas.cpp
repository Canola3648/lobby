// Contas: responde às perguntas de senha num pseudoterminal.
#include <QSignalSpy>
#include <QTest>

#include "contas.h"

namespace {
// Programa falso no lugar de su/passwd: pergunta a senha e confere.
const QString script = QStringLiteral(
    "printf 'Password: '; read a; printf '\\nNew password: '; read b;"
    "[ \"$a\" = certo ] || { echo 'passwd: Authentication token manipulation error'; exit 1; };"
    "[ ${#b} -ge 4 ] || { echo 'BAD PASSWORD: it is too short'; exit 1; }");
}

class TstContas : public QObject
{
    Q_OBJECT
private slots:
    void respondeAsPerguntas_data()
    {
        QTest::addColumn<QStringList>("senhas");
        QTest::addColumn<bool>("ok");
        QTest::addColumn<QString>("mensagem");
        QTest::newRow("certo") << QStringList{"certo", "nova123"} << true << QString();
        QTest::newRow("senha atual errada") << QStringList{"errado", "nova123"} << false << QStringLiteral("Senha atual incorreta.");
        QTest::newRow("nova fraca") << QStringList{"certo", "a"} << false
                                    << QStringLiteral("A nova senha foi recusada: muito curta, simples ou parecida com a atual.");
        QTest::newRow("faltou resposta") << QStringList{"certo"} << false << QStringLiteral("A nova senha foi recusada.");
    }
    void respondeAsPerguntas()
    {
        QFETCH(QStringList, senhas);
        QFETCH(bool, ok);
        QFETCH(QString, mensagem);
        Contas c(nullptr);
        QSignalSpy fim(&c, &Contas::terminou);
        c.executar(QStringLiteral("senha"), {QStringLiteral("sh"), QStringLiteral("-c"), script}, senhas);
        QVERIFY(c.ocupado());
        QVERIFY(fim.wait(5000));
        QCOMPARE(fim.at(0).at(1).toBool(), ok);
        QCOMPARE(fim.at(0).at(2).toString(), mensagem);
        QVERIFY(!c.ocupado());
    }
};

QTEST_GUILESS_MAIN(TstContas)
#include "tst_contas.moc"
