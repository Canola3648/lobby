// Standard footer: silhouette of the device in use on the left and button hints on
// the right. The glyphs change on their own with the device (controller has
// priority).
import QtQuick
import Lobby.Shell

Item {
    id: footerBar
    // List of hints: [{ button: "A", text: "Confirm" }, ...]. Keys: A, B, X, Y, +, L, R.
    property var hints: []

    height: 64
    anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 28; rightMargin: 28 }

    readonly property var keyAction: ({
        "A": Input.Confirm, "B": Input.Back, "X": Input.ActionX,
        "Y": Input.ActionY, "+": Input.Plus, "L": Input.L, "R": Input.R
    })

    Rectangle { anchors { left: parent.left; right: parent.right; top: parent.top } height: 1; color: Theme.line }

    Icon {
        id: silhouette
        objectName: "silhouette"
        anchors { left: parent.left; verticalCenter: parent.verticalCenter }
        width: 56; height: 32
        sourceSize: Qt.size(112, 64)
        // Generic uses the Xbox drawing.
        readonly property string file: Input.deviceName === "generic" ? "xbox" : Input.deviceName
        source: "qrc:/lblaunch/devices/" + file + ".svg"
    }

    Row {
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        spacing: 24
        Repeater {
            model: footerBar.hints
            delegate: Item {
                id: hint
                required property var modelData
                objectName: "hint_" + modelData.btn
                width: row.width; height: 34
                Row {
                    id: row
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Glyph {
                        objectName: "glyph"
                        anchors.verticalCenter: parent.verticalCenter
                        btn: hint.modelData.btn
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: hint.modelData.caption
                        color: Theme.text
                        font.pixelSize: 16
                    }
                }
                // Clicking the hint does the same as the button.
                MouseArea {
                    anchors.fill: parent
                    onClicked: Input.trigger(footerBar.keyAction[hint.modelData.btn])
                }
            }
        }
    }
}
