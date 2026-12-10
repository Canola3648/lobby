// Placeholder screen for shortcuts that do not exist yet (phases 4 to 6).
import QtQuick
import Lobby.Shell

Item {
    id: view
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    property string title: ""
    signal back()

    Component.onCompleted: FocusEngine.scope = view

    Connections {
        target: Input
        function onActionFired(action) { if (action === Input.Back) view.back() }
    }

    Text {
        x: 48; y: 0; height: 76
        verticalAlignment: Text.AlignVCenter
        text: view.title
        color: Theme.text
        font.pixelSize: 22
    }
    Rectangle { x: 28; y: 76; width: parent.width - 56; height: 1; color: Theme.line }
    Text {
        anchors.centerIn: parent
        text: qsTr("This screen arrives in a later phase.")
        color: Theme.secondaryText
        font.pixelSize: 20
    }
    Footer { hints: [{ btn: "B", caption: qsTr("Back") }] }
}
