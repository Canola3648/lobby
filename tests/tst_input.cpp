// Input rules: confirm/back by family, glyphs and controller priority.
#include <QSignalSpy>
#include <QTest>
#include <QCursor>
#include <QGuiApplication>
#include <QWindow>

#include "input.h"

class TstInput : public QObject
{
    Q_OBJECT

private slots:
    void confirmByFamily_data()
    {
        QTest::addColumn<Input::Device>("family");
        QTest::addColumn<Input::Layout>("layout");
        QTest::addColumn<Input::Button>("confirms");
        QTest::addColumn<Input::Button>("back");
        QTest::newRow("nintendo") << Input::Nintendo << Input::LayoutAuto << Input::FaceRight << Input::FaceDown;
        QTest::newRow("xbox") << Input::Xbox << Input::LayoutAuto << Input::FaceDown << Input::FaceRight;
        QTest::newRow("playstation") << Input::PlayStation << Input::LayoutAuto << Input::FaceDown << Input::FaceRight;
        QTest::newRow("generic") << Input::Generic << Input::LayoutAuto << Input::FaceDown << Input::FaceRight;
        QTest::newRow("xbox forced to the right") << Input::Xbox << Input::ConfirmRight << Input::FaceRight << Input::FaceDown;
        QTest::newRow("nintendo forced to the bottom") << Input::Nintendo << Input::ConfirmBottom << Input::FaceDown << Input::FaceRight;
    }
    void confirmByFamily()
    {
        QFETCH(Input::Device, family);
        QFETCH(Input::Layout, layout);
        QFETCH(Input::Button, confirms);
        QFETCH(Input::Button, back);
        QCOMPARE(Input::buttonAction(family, confirms, layout), Input::Confirm);
        QCOMPARE(Input::buttonAction(family, back, layout), Input::Back);
        // X and Y follow the position (top and left) in any layout.
        QCOMPARE(Input::buttonAction(family, Input::FaceUp, layout), Input::ActionX);
        QCOMPARE(Input::buttonAction(family, Input::FaceLeft, layout), Input::ActionY);
    }

    void glyphs_data()
    {
        QTest::addColumn<Input::Device>("device");
        QTest::addColumn<Input::Layout>("layout");
        QTest::addColumn<QStringList>("expected"); // Confirm, Back, X, Y, Plus
        QTest::newRow("xbox") << Input::Xbox << Input::LayoutAuto << QStringList{"A", "B", "Y", "X", "≡"};
        QTest::newRow("playstation") << Input::PlayStation << Input::LayoutAuto << QStringList{"✕", "○", "△", "□", "OPT"};
        QTest::newRow("nintendo") << Input::Nintendo << Input::LayoutAuto << QStringList{"A", "B", "X", "Y", "+"};
        QTest::newRow("keyboard") << Input::Keyboard << Input::LayoutAuto << QStringList{"Enter", "Esc", "F1", "F2", "F3"};
        QTest::newRow("xbox forced to the right") << Input::Xbox << Input::ConfirmRight << QStringList{"B", "A", "Y", "X", "≡"};
    }
    void glyphs()
    {
        QFETCH(Input::Device, device);
        QFETCH(Input::Layout, layout);
        QFETCH(QStringList, expected);
        const QList<Input::Action> actions{Input::Confirm, Input::Back, Input::ActionX, Input::ActionY, Input::Plus};
        for (int i = 0; i < actions.size(); ++i)
            QCOMPARE(Input::glyph(device, actions[i], layout), expected[i]);
    }

    void controllerHasPriority()
    {
        Input e(nullptr);
        QSignalSpy changed(&e, &Input::deviceChanged);
        QCOMPARE(e.device(), Input::Keyboard);

        e.connectController(1, Input::PlayStation);
        QCOMPARE(e.device(), Input::PlayStation);
        QCOMPARE(e.glyphs().value("A").toString(), QStringLiteral("✕"));

        e.connectController(2, Input::Nintendo);
        QCOMPARE(e.device(), Input::Nintendo);

        // The footer follows the controller that gave the last command.
        e.controllerButton(1, Input::FaceDown, true);
        QCOMPARE(e.device(), Input::PlayStation);
        e.controllerButton(2, Input::FaceRight, true);
        QCOMPARE(e.device(), Input::Nintendo);

        e.disconnectController(2);
        QCOMPARE(e.device(), Input::PlayStation);
        e.disconnectController(1);
        QCOMPARE(e.device(), Input::Keyboard);
        QVERIFY(changed.count() >= 5);
    }

    void keyboardDoesNotSwapFooterWithController()
    {
        Input e(nullptr);
        QWindow win;
        qApp->installEventFilter(&e);
        QSignalSpy actions(&e, &Input::actionFired);

        e.connectController(7, Input::Xbox);
        QTest::keyClick(&win, Qt::Key_Return);
        QCOMPARE(actions.count(), 1);
        QCOMPARE(actions.at(0).at(0).value<Input::Action>(), Input::Confirm);
        QCOMPARE(e.device(), Input::Xbox);
        qApp->removeEventFilter(&e);
    }

    void cursorHidesWhenIdleAndReturnsOnMove()
    {
        Input e(nullptr);
        e.setCursorHideTime(200);
        QWindow win;
        win.resize(200, 200);
        win.show();
        qApp->installEventFilter(&e);
        QTest::mouseMove(&win, QPoint(10, 10));
        QVERIFY(e.showCursor());
        QTRY_VERIFY_WITH_TIMEOUT(!e.showCursor(), 1000);
        QCOMPARE(QGuiApplication::overrideCursor()->shape(), Qt::BlankCursor);
        QTest::mouseMove(&win, QPoint(50, 60));
        QVERIFY(e.showCursor());
        QVERIFY(!QGuiApplication::overrideCursor());
        qApp->removeEventFilter(&e);
    }

    void buttonForFamily()
    {
        Input e(nullptr);
        QSignalSpy actions(&e, &Input::actionFired);
        e.connectController(3, Input::Nintendo);
        e.connectController(4, Input::Xbox);
        e.controllerButton(3, Input::FaceRight, true); // Nintendo: direita confirma
        e.controllerButton(4, Input::FaceRight, true); // Xbox: direita volta
        QCOMPARE(actions.count(), 2);
        QCOMPARE(actions.at(0).at(0).value<Input::Action>(), Input::Confirm);
        QCOMPARE(actions.at(1).at(0).value<Input::Action>(), Input::Back);
    }

    void holdDirectionRepeats()
    {
        Input e(nullptr);
        QSignalSpy actions(&e, &Input::actionFired);
        e.connectController(5, Input::Xbox);
        e.controllerButton(5, Input::DpadRight, true);
        QCOMPARE(actions.count(), 1);
        QTRY_VERIFY_WITH_TIMEOUT(actions.count() >= 3, 1000);
        e.controllerButton(5, Input::DpadRight, false);
        const int total = actions.count();
        QTest::qWait(300);
        QCOMPARE(actions.count(), total);
    }

    // Home: press and release = Home; hold = HomeHeld (quick menu).
    void homePressAndHold()
    {
        Input e(nullptr);
        QSignalSpy actions(&e, &Input::actionFired);
        e.connectController(1, Input::Xbox);
        e.controllerButton(1, Input::HomeButton, true);
        QCOMPARE(actions.count(), 0); // only acts on release
        e.controllerButton(1, Input::HomeButton, false);
        QCOMPARE(actions.count(), 1);
        QCOMPARE(actions.at(0).at(0).value<Input::Action>(), Input::Home);

        actions.clear();
        e.controllerButton(1, Input::HomeButton, true);
        QTRY_COMPARE_WITH_TIMEOUT(actions.count(), 1, Input::homeHoldTimeMs + 500);
        QCOMPARE(actions.at(0).at(0).value<Input::Action>(), Input::HomeHeld);
        e.controllerButton(1, Input::HomeButton, false);
        QCOMPARE(actions.count(), 1); // releasing after holding does not become Home
    }

    // Super on the keyboard follows the same rule.
    void superPressAndHold()
    {
        Input e(nullptr);
        QWindow win;
        win.resize(100, 100);
        win.show();
        qApp->installEventFilter(&e);
        QSignalSpy actions(&e, &Input::actionFired);
        QTest::keyPress(&win, Qt::Key_Super_L);
        QTest::keyRelease(&win, Qt::Key_Super_L);
        QCOMPARE(actions.count(), 1);
        QCOMPARE(actions.at(0).at(0).value<Input::Action>(), Input::Home);
        qApp->removeEventFilter(&e);
    }

    // Capture: dedicated button, View + LB (controllers without the button) and
    // Print Screen, also with the game in front.
    void capture()
    {
        Input e(nullptr);
        QWindow win;
        win.resize(100, 100);
        win.show();
        qApp->installEventFilter(&e);
        QSignalSpy actions(&e, &Input::actionFired);
        auto last = [&]() { return actions.last().at(0).value<Input::Action>(); };
        e.connectController(1, Input::Xbox);
        // Press and release = picture (only acts on release).
        e.controllerButton(1, Input::CaptureButton, true);
        QCOMPARE(actions.count(), 0);
        e.controllerButton(1, Input::CaptureButton, false);
        QCOMPARE(last(), Input::Capture);
        // LB alone is L; with View held it becomes capture.
        e.controllerButton(1, Input::LButton, true);
        QCOMPARE(last(), Input::L);
        e.controllerButton(1, Input::LButton, false);
        e.controllerButton(1, Input::MinusButton, true);
        actions.clear();
        e.controllerButton(1, Input::LButton, true);
        QCOMPARE(actions.count(), 0);
        e.controllerButton(1, Input::LButton, false);
        QCOMPARE(last(), Input::Capture);
        e.controllerButton(1, Input::MinusButton, false);
        e.controllerButton(1, Input::LButton, true);
        QCOMPARE(last(), Input::L);
        e.controllerButton(1, Input::LButton, false);
        // In the game: the other buttons do not get through, capture does.
        e.setGameMode(true);
        actions.clear();
        e.controllerButton(1, Input::LButton, true);
        e.controllerButton(1, Input::LButton, false);
        QCOMPARE(actions.count(), 0);
        e.controllerButton(1, Input::CaptureButton, true);
        e.controllerButton(1, Input::CaptureButton, false);
        QCOMPARE(actions.count(), 1);
        QTest::keyClick(&win, Qt::Key_Print);
        QCOMPARE(actions.count(), 2);
        QCOMPARE(last(), Input::Capture);
        qApp->removeEventFilter(&e);
    }

    // Holding capture (button, View + LB or Print Screen) = video; releasing afterwards does not
    // take a picture.
    void captureHeld()
    {
        Input e(nullptr);
        QWindow win;
        win.resize(100, 100);
        win.show();
        qApp->installEventFilter(&e);
        QSignalSpy actions(&e, &Input::actionFired);
        e.connectController(1, Input::Xbox);
        e.setGameMode(true);
        e.controllerButton(1, Input::CaptureButton, true);
        QTRY_COMPARE_WITH_TIMEOUT(actions.count(), 1, Input::homeHoldTimeMs + 500);
        QCOMPARE(actions.last().at(0).value<Input::Action>(), Input::CaptureHeld);
        e.controllerButton(1, Input::CaptureButton, false);
        QCOMPARE(actions.count(), 1);

        e.controllerButton(1, Input::MinusButton, true);
        e.controllerButton(1, Input::LButton, true);
        QTRY_COMPARE_WITH_TIMEOUT(actions.count(), 2, Input::homeHoldTimeMs + 500);
        QCOMPARE(actions.last().at(0).value<Input::Action>(), Input::CaptureHeld);
        e.controllerButton(1, Input::LButton, false);
        e.controllerButton(1, Input::MinusButton, false);
        QCOMPARE(actions.count(), 2);

        QTest::keyPress(&win, Qt::Key_Print);
        QTRY_COMPARE_WITH_TIMEOUT(actions.count(), 3, Input::homeHoldTimeMs + 500);
        QCOMPARE(actions.last().at(0).value<Input::Action>(), Input::CaptureHeld);
        QTest::keyRelease(&win, Qt::Key_Print);
        QCOMPARE(actions.count(), 3);
        qApp->removeEventFilter(&e);
    }

    // With the game in front: keys and buttons go to the game; only Home stays.
    void gameModeOnlyListensToHome()
    {
        Input e(nullptr);
        QWindow win;
        win.resize(100, 100);
        win.show();
        qApp->installEventFilter(&e);
        e.setGameMode(true);
        QSignalSpy actions(&e, &Input::actionFired);
        QSignalSpy activity(&e, &Input::activity);
        QTest::keyClick(&win, Qt::Key_Return);
        QTest::keyClick(&win, Qt::Key_Escape);
        QTest::keyClick(&win, Qt::Key_Left);
        e.connectController(2, Input::Xbox);
        e.controllerButton(2, Input::FaceDown, true);
        e.controllerButton(2, Input::FaceDown, false);
        QCOMPARE(actions.count(), 0);
        QVERIFY(activity.count() > 0); // ainda conta como uso
        e.controllerButton(2, Input::HomeButton, true);
        e.controllerButton(2, Input::HomeButton, false);
        QCOMPARE(actions.count(), 1);
        QCOMPARE(actions.at(0).at(0).value<Input::Action>(), Input::Home);
        e.setGameMode(false);
        QTest::keyClick(&win, Qt::Key_Return);
        QCOMPARE(actions.count(), 2);
        qApp->removeEventFilter(&e);
    }
};

QTEST_MAIN(TstInput)
#include "tst_input.moc"
