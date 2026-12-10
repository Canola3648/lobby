// Read-only row (e.g. IP address): does not take the selection.
import QtQuick
import Lobby.Shell

Item {
    id: info
    property string label: ""
    property string value: ""
    width: parent ? parent.width : 600
    height: 50
    Text {
        x: 16; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - textValue.width - 48
        text: info.label
        color: Theme.text
        font.pixelSize: 17
        elide: Text.ElideRight
    }
    Text {
        id: textValue
        objectName: "value"
        anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
        text: info.value
        color: Theme.softText
        font.pixelSize: 15
    }
    Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.weakLine }
}
