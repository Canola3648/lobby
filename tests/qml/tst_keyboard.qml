// Teclado virtual: abre com controle, digita, apaga, espaço, OK e cancelar.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 1280; height: 720

    InputField { id: field; x: 100; y: 100; width: 300; caption: "Maou"; max: 6 }
    Loader { anchors.fill: parent; active: Keyboard.isOpen; sourceComponent: VirtualKeyboard {} }

    TestCase {
        name: "VirtualKeyboard"
        when: windowShown

        function init() {
            FocusEngine.scope = null
            field.caption = "Maou"
            Input.connectController(301, Input.Xbox)
            FocusEngine.select(field)
        }
        function cleanup() {
            Keyboard.close()
            Input.disconnectController(301)
        }
        function keyboard() { return findChild(root, "virtualKeyboard") }

        function test_typeAndConfirm() {
            Input.trigger(Input.Confirm)
            verify(Keyboard.isOpen)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "key_2_0") // "a"
            Input.trigger(Input.Confirm)
            compare(keyboard().caption, "Maoua")
            Input.trigger(Input.Back) // B apaga
            compare(keyboard().caption, "Maou")
            Input.trigger(Input.LeftStick) // maiúscula
            Input.trigger(Input.Confirm)
            compare(keyboard().caption, "MaouA")
            Input.trigger(Input.ActionY) // espaço
            Input.trigger(Input.ActionY) // passou do limite
            compare(keyboard().caption, "MaouA ")
            verify(keyboard().notice.indexOf("Limite") === 0)
            Input.trigger(Input.Plus) // OK
            verify(!Keyboard.isOpen)
            compare(field.caption, "MaouA ")
            // A seleção volta para o campo.
            compare(FocusEngine.current, field)
        }

        function test_cursorAndCancel() {
            Input.trigger(Input.Confirm)
            Input.trigger(Input.L)
            Input.trigger(Input.L)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "key_2_0")
            Input.trigger(Input.Confirm)
            compare(keyboard().caption, "Maaou")
            Input.trigger(Input.ActionX) // cancelar
            verify(!Keyboard.isOpen)
            compare(field.caption, "Maou")
        }

        function test_noControllerTypesDirectly() {
            Input.disconnectController(301)
            Input.trigger(Input.Confirm)
            verify(!Keyboard.isOpen)
            verify(field.editing)
            keyClick(Qt.Key_X)
            compare(field.caption, "Maoux")
            keyClick(Qt.Key_Return)
            verify(!field.editing)
        }
    }
}
