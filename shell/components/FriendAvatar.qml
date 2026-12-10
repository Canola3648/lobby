// Circle of an online service friend: the name's initial in a color taken from
// the ID, with the green dot when online. (The real avatar arrives with the
// profile message, in Phase 4.)
import QtQuick
import Lobby.Shell

Item {
    id: av
    property string name: ""
    property string friendId: ""
    property bool online: false
    property int size: 56
    width: size; height: size
    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Social.friendColor(av.friendId)
        Text {
            anchors.centerIn: parent
            text: av.name.length > 0 ? av.name[0].toUpperCase() : "?"
            color: "white"
            font { pixelSize: av.size * 0.45; weight: Font.Bold }
        }
    }
    Rectangle {
        visible: av.online
        anchors { right: parent.right; bottom: parent.bottom }
        width: av.size * 0.3; height: width; radius: width / 2
        color: Theme.accent
        border { color: Theme.background; width: 2 }
    }
}
