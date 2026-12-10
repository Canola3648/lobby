// Conversas: os amigos com mensagens, as não lidas primeiro. A abre a conversa.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property bool isOpen: Social.currentState !== "noService" && Social.currentState !== "locked"
    property string openId: ""
    readonly property var list: Social.friends.slice().sort((a, b) => b.unread - a.unread)

    OfflineNotice { visible: !sectionItem.isOpen }
    Message {
        visible: sectionItem.isOpen && Social.friends.length === 0
        caption: "As conversas com os seus amigos aparecem aqui."
    }
    Repeater {
        model: sectionItem.isOpen ? sectionItem.list : []
        FriendRow {
            required property var modelData
            objectName: "conversation_" + modelData.name
            friendInfo: modelData
            detail: modelData.unread > 0 ? (modelData.unread === 1 ? "1 mensagem nova" : modelData.unread + " mensagens novas")
                     : modelData.queued > 0 ? "Esperando " + modelData.name + " ficar online"
                     : (modelData.online ? "Online" : "Offline")
            onConfirmed: { sectionItem.openId = modelData.id; sectionItem.view.openSubscreen(modelData.name, conversation) }
        }
    }
    Component { id: conversation; Conversation { view: sectionItem.view; friendId: sectionItem.openId } }
}
