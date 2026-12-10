// Row with a value adjusted by Left/Right (e.g. day, hour). The value appears
// between arrows; the mouse clicks the arrows.
import QtQuick
import Lobby.Shell

FocusableArea {
    id: row
    property string label: ""
    property string value: ""
    property string rowStyle: "subscreen"
    signal adjust(int direction)

    sideCapture: true
    onSide: (d) => adjust(d)
    width: parent ? parent.width : 600
    height: 60

    Rectangle {
        anchors.fill: parent
        color: row.selected ? Theme.selected : "transparent"
        border { color: row.selected ? Theme.accent : "transparent"; width: 3 }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1; color: Theme.weakLine; visible: !row.selected
    }
    Text {
        x: 18; anchors.verticalCenter: parent.verticalCenter
        text: row.label
        color: Theme.text
        font.pixelSize: 19
    }
    Row {
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        spacing: 6
        Arrow { caption: "‹"; onTapped: row.adjust(-1) }
        Text {
            width: 140
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignHCenter
            text: row.value
            color: Theme.accent
            font.pixelSize: 19
        }
        Arrow { caption: "›"; onTapped: row.adjust(1) }
    }

    component Arrow: Text {
        signal tapped()
        property string caption: ""
        width: 28; height: 40
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: caption
        color: row.selected ? Theme.text : Theme.disabledText
        font.pixelSize: 28
        MouseArea { anchors.fill: parent; onClicked: parent.tapped() }
    }
}
