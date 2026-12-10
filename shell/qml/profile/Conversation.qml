// Conversation with a friend (User page subscreen): the latest messages in
// bubbles (mine on the right) and the field to write below. The text comes from
// the on-screen keyboard (controller) or the physical keyboard.
import QtQuick
import Lobby.Shell

Column {
    id: conversation
    objectName: "conversation"
    property var view
    property string friendId: ""
    property var messages: []
    readonly property var friendInfo: { Social.friends; return Social.friendInfo(friendId) }
    width: parent ? parent.width : 920
    spacing: 14

    function refresh() { Social.requestHistory(friendId); Social.markRead(friendId) }
    Component.onCompleted: refresh()
    Connections {
        target: Social
        function onHistoryArrived(id, list) { if (id === conversation.friendId) conversation.messages = list }
        function onReceivedMessage(id) { if (id === conversation.friendId) conversation.refresh() }
        function onMessageChanged(id) { if (id === conversation.friendId) Social.requestHistory(conversation.friendId) }
    }
    function send() {
        if (field.caption.trim() === "") return
        Social.send(friendId, field.caption)
        field.caption = ""
    }
    function messageState(m) {
        if (!m.my) return ""
        return m.currentState === "delivered" ? qsTr("Delivered") : m.currentState === "sent" ? qsTr("Sent") : qsTr("Queued")
    }

    Message {
        visible: conversation.messages.length === 0
        caption: qsTr("No messages yet. Say hi!")
    }
    Repeater {
        model: conversation.messages
        Item {
            id: bubble
            required property var modelData
            width: conversation.width
            height: background.height
            Rectangle {
                id: background
                x: bubble.modelData.my ? parent.width - width : 0
                width: Math.min(620, Math.max(caption.implicitWidth, footerBar.implicitWidth) + 36)
                height: caption.height + footerBar.height + 26
                radius: 16
                color: bubble.modelData.my ? Theme.accent : Theme.card
                Text {
                    id: caption
                    x: 18; y: 12
                    width: parent.width - 36
                    text: bubble.modelData.caption
                    color: bubble.modelData.my ? Theme.background : Theme.text
                    font.pixelSize: 18
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                }
                Text {
                    id: footerBar
                    anchors { right: parent.right; rightMargin: 18; top: caption.bottom; topMargin: 4 }
                    text: new Date(bubble.modelData.when).toLocaleString(Qt.locale(), Locale.ShortFormat)
                          + (bubble.modelData.my ? " · " + conversation.messageState(bubble.modelData) : "")
                    color: bubble.modelData.my ? Qt.darker(Theme.background, 0.7) : Theme.softText
                    font.pixelSize: 12
                }
            }
        }
    }
    Text {
        visible: conversation.friendInfo.online === false
        width: parent.width
        text: (conversation.friendInfo.name ?? "") + qsTr(" is offline. Messages wait in the queue and are delivered when they come online.")
        color: Theme.softText
        font.pixelSize: 14
        wrapMode: Text.WordWrap
    }
    Row {
        width: parent.width
        spacing: 16
        InputField {
            id: field
            objectName: "messageField"
            width: parent.width - send.width - 16
            max: 2000
            question: qsTr("Write the message.")
            placeholder: qsTr("Write here")
        }
        DialogButton {
            id: send
            objectName: "sendMessage"
            anchors.bottom: parent.bottom
            width: 160
            primary: true
            caption: qsTr("Send")
            isEnabled: field.caption.trim() !== ""
            onConfirmed: conversation.send()
        }
    }
}
