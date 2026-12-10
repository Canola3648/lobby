// Group title in a settings list (e.g. "Connection status").
import QtQuick
import Lobby.Shell

Item {
    id: group
    property string caption: ""
    width: parent ? parent.width : 600
    height: 40
    Rectangle { x: 0; y: 20; width: 3; height: 16; color: Theme.disabledText }
    Text {
        x: 11; y: 20; height: 16
        verticalAlignment: Text.AlignVCenter
        text: group.caption
        color: Theme.secondaryText
        font.pixelSize: 13
    }
}
