// Add friend (online service, TermChat). Without a server there is no search:
// friends exchange the full ID (tc1:...). With the controller, the easy way is
// by file: "Save my ID to Downloads" and "Add from a file".
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property bool isOpen: Social.currentState !== "noService" && Social.currentState !== "locked"
    readonly property var received: Social.requests.filter(p => p.currentState === "pending_in")
    readonly property var sent: Social.requests.filter(p => p.currentState === "pending_out")
    readonly property string comingSoon: qsTr("Not available yet. For now, exchange IDs with your friend (by file or by typing).")

    OfflineNotice { visible: !sectionItem.isOpen }

    Column {
        width: parent.width
        visible: sectionItem.isOpen
        SettingRow {
            objectName: "receivedRow"
            label: qsTr("Friend requests received")
            value: sectionItem.received.length > 0 ? String(sectionItem.received.length) : ""
            onConfirmed: sectionItem.received.length > 0 ? sectionItem.view.openSubscreen(label, receivedPage)
                                                     : sectionItem.view.notify(qsTr("No requests received."))
        }
        SettingRow {
            objectName: "myIdRow"
            label: qsTr("Save my ID to Downloads")
            note: Social.myId !== "" ? qsTr("Your ID: ") + Social.myId.slice(0, 24) + "..."
                                      : qsTr("The ID shows up when the connection to the Tor network finishes.")
            onConfirmed: {
                const file = Social.exportMyId()
                sectionItem.view.notify(file !== "" ? qsTr("Saved to Downloads:\n") + file.split("/").pop() + qsTr("\n\nSend this file to your friend. They choose \"Add from a file\".")
                                                 : qsTr("Your ID isn't ready yet. Wait until you are Online."))
            }
        }
        SettingRow {
            objectName: "fileRow"
            label: qsTr("Add from a file in Downloads")
            onConfirmed: {
                const ids = Social.idsInDownloads()
                if (ids.length === 0) {
                    sectionItem.view.notify(qsTr("No file with an ID in the Downloads folder.\nAsk your friend for the \"Lobby ID\" file and put it in Downloads."))
                    return
                }
                sectionItem.view.choose(qsTr("Add from a file"), ids.map(i => i.name + "  (" + i.file + ")"), -1, (i) => {
                    Social.addFriend(ids[i].id, ids[i].name)
                    sectionItem.view.notify(qsTr("Friend request sent to ") + ids[i].name + ".")
                })
            }
        }
        SettingRow {
            objectName: "rowById"
            label: qsTr("Add by typing the ID")
            onConfirmed: sectionItem.view.openSubscreen(label, byIdPage)
        }
        SettingRow { label: qsTr("Search for users nearby"); onConfirmed: sectionItem.view.notify(sectionItem.comingSoon) }
        SettingRow {
            objectName: "sentRow"
            label: qsTr("Friend requests sent")
            value: sectionItem.sent.length > 0 ? String(sectionItem.sent.length) : ""
            onConfirmed: sectionItem.sent.length > 0 ? sectionItem.view.openSubscreen(label, sentPage)
                                                    : sectionItem.view.notify(qsTr("No requests sent."))
        }
    }

    // Received: A chooses to accept or decline.
    Component {
        id: receivedPage
        Column {
            Repeater {
                model: sectionItem.received
                FriendRow {
                    required property var modelData
                    friendInfo: modelData
                    detail: qsTr("Wants to be your friend")
                    onConfirmed: sectionItem.view.choose(modelData.name, [qsTr("Accept"), qsTr("Decline")], 0, (i) => {
                        if (i === 0) Social.accept(modelData.id); else Social.reject(modelData.id)
                        if (sectionItem.received.length <= 1) sectionItem.view.closeSubscreen()
                    })
                }
            }
        }
    }
    // Enviadas: A cancela.
    Component {
        id: sentPage
        Column {
            Repeater {
                model: sectionItem.sent
                FriendRow {
                    required property var modelData
                    friendInfo: modelData
                    detail: qsTr("Waiting for a reply")
                    onConfirmed: sectionItem.view.confirm(qsTr("Cancel the request to ") + modelData.name + "?", qsTr("Cancel request"), () => {
                        Social.removeFriend(modelData.id)
                        if (sectionItem.sent.length <= 1) sectionItem.view.closeSubscreen()
                    })
                }
            }
        }
    }
    // Type the ID (physical or on-screen keyboard) and the friend's name.
    Component {
        id: byIdPage
        Column {
            id: page
            spacing: 18
            InputField {
                id: idField
                objectName: "friendIdField"
                width: parent.width
                label: qsTr("Friend ID (starts with tc1:)")
                max: 140
                question: qsTr("Enter your friend's ID.")
            }
            InputField {
                id: nameField
                objectName: "friendNameField"
                width: parent.width
                label: qsTr("Friend's name")
                max: 32
                question: qsTr("Enter your friend's name.")
            }
            Text {
                visible: idField.caption !== "" && Social.extractId(idField.caption) === ""
                text: qsTr("This ID doesn't look right. It starts with tc1: and has about 113 letters and numbers.")
                color: Theme.error
                font.pixelSize: 14
            }
            DialogButton {
                objectName: "sendRequest"
                width: 320
                primary: true
                caption: qsTr("Send request")
                isEnabled: Social.extractId(idField.caption) !== "" && nameField.caption.trim() !== ""
                onConfirmed: {
                    Social.addFriend(Social.extractId(idField.caption), nameField.caption.trim())
                    sectionItem.view.closeSubscreen()
                    sectionItem.view.notify(qsTr("Friend request sent to ") + nameField.caption.trim() + ".")
                }
            }
        }
    }
}
