// Friend list of the online service (TermChat): online first. A opens the
// conversation; + asks whether to remove the friend.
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
        caption: qsTr("Send friend requests to the users you want to play online with! \"Add friend\" has your ID and the way to add someone else's.")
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
                    sectionItem.view.confirm("Remover " + a.name + qsTr(" from your friend list?\nYou will no longer see each other online and the conversation will be deleted."),
                                         qsTr("Remove"), () => Social.removeFriend(a.id))
                }
            }
        }
    }
    Component { id: conversation; Conversation { view: sectionItem.view; friendId: sectionItem.openId } }
}
