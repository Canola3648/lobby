// Accounts: answers the password prompts in a pseudo-terminal.
#include <QSignalSpy>
#include <QTest>

#include "accounts.h"

namespace {
// Fake program instead of su/passwd: asks for the password and checks it.
const QString script = QStringLiteral(
    "printf 'Password: '; read a; printf '\\nNew password: '; read b;"
    "[ \"$a\" = certo ] || { echo 'passwd: Authentication token manipulation error'; exit 1; };"
    "[ ${#b} -ge 4 ] || { echo 'BAD PASSWORD: it is too short'; exit 1; }");
}

class TstAccounts : public QObject
{
    Q_OBJECT
private slots:
    void answersQuestions_data()
    {
        QTest::addColumn<QStringList>("passwords");
        QTest::addColumn<bool>("ok");
        QTest::addColumn<QString>("message");
        QTest::newRow("certo") << QStringList{"certo", "nova123"} << true << QString();
        QTest::newRow("wrong current password") << QStringList{"errado", "nova123"} << false << QStringLiteral("Incorrect current password.");
        QTest::newRow("nova fraca") << QStringList{"certo", "a"} << false
                                    << QStringLiteral("The new password was rejected: too short, too simple or too similar to the current one.");
        QTest::newRow("faltou resposta") << QStringList{"certo"} << false << QStringLiteral("The new password was rejected.");
    }
    void answersQuestions()
    {
        QFETCH(QStringList, passwords);
        QFETCH(bool, ok);
        QFETCH(QString, message);
        Accounts c(nullptr);
        QSignalSpy endPos(&c, &Accounts::ended);
        c.run(QStringLiteral("password"), {QStringLiteral("sh"), QStringLiteral("-c"), script}, passwords);
        QVERIFY(c.busy());
        QVERIFY(endPos.wait(5000));
        QCOMPARE(endPos.at(0).at(1).toBool(), ok);
        QCOMPARE(endPos.at(0).at(2).toString(), message);
        QVERIFY(!c.busy());
    }
};

QTEST_GUILESS_MAIN(TstAccounts)
#include "tst_accounts.moc"
