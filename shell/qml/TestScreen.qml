// Phase 1 test screen: side menu + tile grid + buttons, to navigate with
// controller, keyboard and mouse and see the footer change on its own.
import QtQuick
import Lobby.Shell

Item {
    id: view
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    property string lastAction: "—"
    property string message: qsTr("Navigate with the controller, the arrow keys or the mouse.")
    property int simulated: 0 // 0 nenhum, 1 PlayStation, 2 Nintendo

    readonly property var layoutNames: [qsTr("Automatic"), qsTr("Confirm on the bottom"), qsTr("Confirm on the right")]

    Connections {
        target: Input
        function onActionFired(action) {
            view.lastAction = view.actionName(action)
            if (action === Input.Back) view.message = qsTr("Back.")
            else if (action === Input.ActionX) Input.forcedLayout = (Input.forcedLayout + 1) % 3
            else if (action === Input.ActionY) view.switchSimulated()
            else if (action === Input.Home) view.message = "Home."
        }
    }

    function actionName(action) {
        return [qsTr("None"), qsTr("Up"), qsTr("Down"), qsTr("Left"), qsTr("Right"), qsTr("Confirm"), qsTr("Back"),
                "X", "Y", qsTr("Plus"), qsTr("Minus"), "L", "R", "Home"][action] ?? String(action)
    }

    // Without the controllers at hand: simulates a PlayStation or Nintendo to see
    // the glyphs.
    function switchSimulated() {
        Input.disconnectController(9001)
        simulated = (simulated + 1) % 3
        if (simulated === 1) Input.connectController(9001, Input.PlayStation)
        else if (simulated === 2) Input.connectController(9001, Input.Nintendo)
    }

    // Header
    Text {
        x: 48; y: 26
        text: qsTr("Navigation test")
        color: Theme.text
        font.pixelSize: 26
    }
    Rectangle { x: 28; y: 76; width: view.width - 56; height: 1; color: Theme.line }

    // Menu lateral
    Column {
        id: menu
        x: 48; y: 100
        spacing: 10
        Repeater {
            model: [qsTr("Home"), qsTr("Controllers"), qsTr("Screen"), qsTr("Sound"), qsTr("System")]
            delegate: Selectable {
                required property string modelData
                required property int index
                objectName: "menu" + index
                initial: index === 0
                width: 260; height: 52
                background: selected ? Theme.panel : "transparent"
                onConfirmed: view.message = "Menu: " + modelData
                Text {
                    anchors { left: parent.left; leftMargin: 18; verticalCenter: parent.verticalCenter }
                    text: parent.parent.modelData
                    color: Theme.text
                    font.pixelSize: 18
                }
            }
        }
    }

    // Tile grid
    Grid {
        id: grid
        x: 360; y: 104
        columns: 4
        spacing: 18
        Repeater {
            model: 8
            delegate: Selectable {
                required property int index
                objectName: "tile" + index
                width: 190; height: 150
                background: Qt.hsla(0.42 + index * 0.06, 0.25, 0.32, 1)
                onConfirmed: view.message = qsTr("Opened tile ") + (index + 1) + "."
                Text {
                    anchors.centerIn: parent
                    text: String(parent.parent.index + 1)
                    color: Theme.text
                    font.pixelSize: 40
                }
            }
        }
    }

    // Buttons
    Row {
        x: 360; y: 460
        spacing: 18
        Repeater {
            model: [qsTr("Cancel"), qsTr("Delete")]
            delegate: Selectable {
                required property string modelData
                width: 200; height: 52
                bolt: 26
                onConfirmed: view.message = modelData + "."
                Text {
                    anchors.centerIn: parent
                    text: parent.parent.modelData
                    color: Theme.text
                    font.pixelSize: 18
                }
            }
        }
    }

    // Input state
    Column {
        x: 360; y: 540
        spacing: 6
        Text { text: view.message; color: Theme.text; font.pixelSize: 18 }
        Text {
            objectName: "currentState"
            text: qsTr("Device: ") + Input.deviceName + qsTr(" · controllers: ") + Input.controllerCount
                  + " · layout: " + view.layoutNames[Input.forcedLayout] + qsTr(" · last action: ") + view.lastAction
            color: Theme.secondaryText
            font.pixelSize: 14
        }
    }

    Footer {
        hints: [
            { btn: "X", caption: "Layout" },
            { btn: "Y", caption: qsTr("Simulate controller") },
            { btn: "B", caption: qsTr("Back") },
            { btn: "A", caption: "OK" }
        ]
    }
}
