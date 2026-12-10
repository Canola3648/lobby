// Linha de um amigo (Lista de amigos, Conversas e pedidos): círculo, nome,
// estado e contador de mensagens não lidas.
import QtQuick
import Lobby.Shell

FocusableArea {
    id: row
    property var friendInfo: ({})
    property string detail: friendInfo.online ? "Online" : "Offline"
    width: parent ? parent.width : 600
    height: 84
    Rectangle {
        anchors.fill: parent
        color: row.selected ? Theme.selected : "transparent"
        border { color: row.selected ? Theme.accent : "transparent"; width: 3 }
    }
    FriendAvatar {
        id: circle
        x: 18; anchors.verticalCenter: parent.verticalCenter
        name: row.friendInfo.name ?? ""
        friendId: row.friendInfo.id ?? ""
        online: row.friendInfo.online ?? false
    }
    Column {
        anchors { left: circle.right; leftMargin: 18; right: counter.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
        spacing: 4
        Text {
            width: parent.width
            text: row.friendInfo.name ?? ""
            color: Theme.text
            font.pixelSize: 19
            elide: Text.ElideRight
        }
        Text {
            text: row.detail
            color: row.friendInfo.online ? Theme.accent : Theme.softText
            font.pixelSize: 14
        }
    }
    Rectangle {
        id: counter
        anchors { right: parent.right; rightMargin: 22; verticalCenter: parent.verticalCenter }
        visible: (row.friendInfo.unread ?? 0) > 0
        width: Math.max(28, number.implicitWidth + 14); height: 28; radius: 14
        color: Theme.accent
        Text { id: number; anchors.centerIn: parent; text: row.friendInfo.unread ?? 0; color: Theme.background; font { pixelSize: 14; weight: Font.Bold } }
    }
    Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
}
