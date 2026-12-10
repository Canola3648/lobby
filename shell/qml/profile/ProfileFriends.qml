// Lista de amigos do Serviço online (TermChat): online primeiro. A abre a
// conversa; + pergunta se quer remover o amigo.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property bool isOpen: Social.currentState !== "noService" && Social.currentState !== "locked"
    property string openId: ""

    OfflineNotice { visible: !sectionItem.isOpen }
    Message {
        visible: sectionItem.isOpen && Social.friends.length === 0
        caption: "Envie solicitações de amizade aos usuários com quem quer jogar online! Em \"Adicionar amigo\" estão o seu ID e o jeito de adicionar o de outra pessoa."
    }
    Repeater {
        model: sectionItem.isOpen ? Social.friends : []
        FriendRow {
            id: row
            required property var modelData
            objectName: "friend_" + modelData.name
            friendInfo: modelData
            onConfirmed: { sectionItem.openId = modelData.id; sectionItem.view.openSubscreen(modelData.name, conversation) }
            Connections {
                target: Input
                enabled: row.selected && !sectionItem.view.layerOpen && !Input.cardOpen
                function onActionFired(action) {
                    if (action !== Input.Plus) return
                    const a = row.friendInfo
                    sectionItem.view.confirm("Remover " + a.name + " da lista de amigos?\nVocês deixam de se ver online e a conversa é apagada.",
                                         "Remover", () => Social.unregister(a.id))
                }
            }
        }
    }
    Component { id: conversation; Conversation { view: sectionItem.view; friendId: sectionItem.openId } }
}
