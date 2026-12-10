// Motor de foco: navegação espacial numa grade, itens invisíveis e escopo.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 800; height: 600

    // Grade 3x3 de 100x100 com espaço de 20.
    Repeater {
        id: grid
        model: 9
        FocusableArea {
            required property int index
            objectName: "a" + index
            x: 20 + (index % 3) * 120
            y: 20 + Math.floor(index / 3) * 120
            width: 100; height: 100
        }
    }

    // Item à direita, desalinhado: só deve ser alcançado pela linha mais próxima.
    FocusableArea { id: far; x: 600; y: 260; width: 100; height: 100 }

    Item {
        id: dialog
        FocusableArea { id: d0; x: 300; y: 450; width: 80; height: 40; initial: true }
        FocusableArea { id: d1; x: 400; y: 450; width: 80; height: 40 }
    }

    TestCase {
        name: "MotorFoco"
        when: windowShown

        function a(i) { return grid.itemAt(i) }

        function init() {
            FocusEngine.scope = null
            FocusEngine.select(a(0))
            for (let i = 0; i < 9; ++i) { a(i).visible = true; a(i).isEnabled = true }
        }

        function test_grid() {
            verify(FocusEngine.moveFocus(Input.Right)); compare(FocusEngine.current, a(1))
            verify(FocusEngine.moveFocus(Input.Down)); compare(FocusEngine.current, a(4))
            verify(FocusEngine.moveFocus(Input.Left)); compare(FocusEngine.current, a(3))
            verify(FocusEngine.moveFocus(Input.Up)); compare(FocusEngine.current, a(0))
            verify(a(0).selected)
            verify(!a(3).selected)
        }

        function test_edge() {
            verify(!FocusEngine.moveFocus(Input.Up))
            verify(!FocusEngine.moveFocus(Input.Left))
            compare(FocusEngine.current, a(0))
        }

        function test_skipsInvisibleAndDisabled() {
            a(1).visible = false
            verify(FocusEngine.moveFocus(Input.Right)); compare(FocusEngine.current, a(2))
            FocusEngine.select(a(0))
            a(3).isEnabled = false
            verify(FocusEngine.moveFocus(Input.Down)); compare(FocusEngine.current, a(6))
        }

        function test_sidesOnlyInSameRow() {
            FocusEngine.select(a(5)) // linha do meio: "distante" está fora da faixa
            verify(!FocusEngine.moveFocus(Input.Right))
            FocusEngine.select(a(8)) // última linha: mesma faixa
            verify(FocusEngine.moveFocus(Input.Right)); compare(FocusEngine.current, far)
        }

        function test_fixedNeighbor() {
            a(4).up = a(8)
            FocusEngine.select(a(4))
            verify(FocusEngine.moveFocus(Input.Up)); compare(FocusEngine.current, a(8))
            a(4).up = null
        }

        function test_scope() {
            FocusEngine.scope = dialog
            compare(FocusEngine.current, d0)
            verify(FocusEngine.moveFocus(Input.Right)); compare(FocusEngine.current, d1)
            verify(!FocusEngine.moveFocus(Input.Up)) // a grade fica fora do escopo
        }

        function test_keyboardAndConfirm() {
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy {}', root)
            spy.target = a(1); spy.signalName = "confirmed"
            keyClick(Qt.Key_Right)
            compare(FocusEngine.current, a(1))
            keyClick(Qt.Key_Return)
            compare(spy.count, 1)
        }

        function test_mouse() {
            mouseMove(root, a(8).x + 50, a(8).y + 50)
            compare(FocusEngine.current, a(8))
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy {}', root)
            spy.target = a(7); spy.signalName = "confirmed"
            mouseClick(root, a(7).x + 50, a(7).y + 50)
            compare(FocusEngine.current, a(7))
            compare(spy.count, 1)
        }
    }
}
