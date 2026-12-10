// Footer: glyphs and silhouette change with the device; the controller has
// priority.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 1280; height: 720

    Footer {
        id: footerBar
        hints: [{ btn: "B", caption: "Back" }, { btn: "A", caption: "OK" }]
    }

    TestCase {
        name: "Footer"
        when: windowShown

        function glyph(btn) {
            const hint = findChild(footerBar, "hint_" + btn)
            return findChild(hint, "glyph").caption
        }
        function silhouette() { return String(findChild(footerBar, "silhouette").source) }

        function cleanup() {
            Input.disconnectController(101)
            Input.disconnectController(102)
            Input.forcedLayout = Input.LayoutAuto
        }

        function test_noControllerShowsKeyboard() {
            compare(Input.deviceName, "keyboard")
            compare(glyph("A"), "Enter")
            compare(glyph("B"), "Esc")
            verify(silhouette().endsWith("keyboard.svg"))
        }

        function test_switchesWithController() {
            Input.connectController(101, Input.PlayStation)
            compare(glyph("A"), "✕")
            verify(silhouette().endsWith("playstation.svg"))
            Input.connectController(102, Input.Nintendo)
            compare(glyph("A"), "A")
            compare(glyph("B"), "B")
            verify(silhouette().endsWith("nintendo.svg"))
            // Command on the PlayStation: the footer goes back to it.
            Input.controllerButton(101, Input.FaceUp, true)
            verify(silhouette().endsWith("playstation.svg"))
            // Keyboard with a controller connected does not change the footer.
            keyClick(Qt.Key_Escape)
            compare(Input.deviceName, "playstation")
        }

        function test_forcedLayout() {
            Input.connectController(101, Input.Xbox)
            compare(glyph("A"), "A")
            Input.forcedLayout = Input.ConfirmRight
            compare(glyph("A"), "B")
            compare(glyph("B"), "A")
        }

        function test_imagesLoad() {
            for (const d of [Input.Xbox, Input.PlayStation, Input.Nintendo, Input.Generic]) {
                Input.connectController(101, d)
                tryCompare(findChild(footerBar, "silhouette"), "status", Image.Ready)
            }
        }
    }
}
