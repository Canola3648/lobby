// Tela de bloqueio: Continuar, três toques no mesmo botão e Voltar.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 1280; height: 720

    Component { id: lockComponent; LockScreen {} }

    TestCase {
        name: "Bloqueio"
        when: windowShown

        function create() {
            const t = createTemporaryObject(lockComponent, root)
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "unlocked" }', root)
            spy.target = t
            return [t, spy]
        }

        function test_threeTapsOnSameButton() {
            const [t, spy] = create()
            compare(t.step, 0)
            Input.trigger(Input.Confirm)
            compare(t.step, 1)
            Input.trigger(Input.ActionX)
            Input.trigger(Input.ActionX)
            compare(t.touches, 2)
            Input.trigger(Input.Confirm) // outro botão recomeça a contagem
            compare(t.touches, 1)
            Input.trigger(Input.Confirm)
            Input.trigger(Input.Confirm)
            compare(spy.count, 1)
        }

        function test_back() {
            const [t, spy] = create()
            Input.trigger(Input.Confirm)
            Input.trigger(Input.Right)
            Input.trigger(Input.Back)
            compare(t.step, 0)
            compare(t.touches, 0)
            compare(spy.count, 0)
        }

        function test_featured() {
            const [t] = create()
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "openFeatured" }', root)
            spy.target = t
            Input.trigger(Input.ActionY)
            compare(spy.count, 1)
        }

        function test_mouse() {
            const [t, spy] = create()
            mouseClick(findChild(t, "idleHomeButton"))
            compare(t.step, 1)
            const btn = findChild(t, "unlockHomeButton")
            mouseClick(btn); mouseClick(btn); mouseClick(btn)
            compare(spy.count, 1)
        }
    }
}
