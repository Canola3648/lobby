// User settings: profile, play history, friends and help.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property string noService: qsTr("The online service doesn't exist yet. This option will work when it becomes available.")

    // The setting keeps a stable value ("all", "friends", "best", "nobody");
    // the panel shows the label in the interface language.
    readonly property var whoCanSeeLabels: ({ all: qsTr("All users"), friends: qsTr("Friends"),
                                             best: qsTr("Best friends"), nobody: qsTr("Nobody") })
    function whoCanSeeOption(key, title, values, labels) {
        view.choose(title, labels, Math.max(0, values.indexOf(Settings.value(key))),
                    (i) => Settings.set(key, values[i]))
    }

    GroupTitle { caption: qsTr("Profile settings") }
    SettingRow {
        objectName: "row_nickname"
        label: qsTr("Nickname"); value: User.nickname
        onConfirmed: sectionItem.view.openSubscreen(label, editNickname)
    }
    SettingRow {
        objectName: "row_editIcon"
        label: qsTr("Edit icon")
        onConfirmed: sectionItem.view.openSubscreen(label, editIcon)
    }
    SettingRow {
        objectName: "row_history"
        label: qsTr("Play history settings")
        onConfirmed: sectionItem.view.openSubscreen(label, history)
    }
    GroupTitle { caption: qsTr("Friend settings") }
    SettingRow {
        objectName: "row_friends"
        label: qsTr("Friend settings")
        onConfirmed: sectionItem.view.openSubscreen(label, friends)
    }
    SettingRow { label: qsTr("Manage blocked users"); onConfirmed: sectionItem.view.notify(qsTr("No blocked users.")) }
    GroupTitle { caption: qsTr("Gallery") }
    SettingRow { label: qsTr("Social media posts"); onConfirmed: sectionItem.view.notify(sectionItem.noService) }

    Component { id: editNickname; EditNickname { view: sectionItem.view } }
    Component { id: editIcon; SectionAvatar { view: sectionItem.view } }
    Component {
        id: history
        Column {
            SettingRow {
                rowStyle: "subscreen"
                label: qsTr("Who can see your play history?")
                value: sectionItem.whoCanSeeLabels[Settings.value("profile/historyVisible", Settings.revision)] ?? ""
                onConfirmed: sectionItem.whoCanSeeOption("profile/historyVisible", label, ["all", "friends", "best", "nobody"],
                                                [qsTr("All users"), qsTr("Friends"), qsTr("Best friends"), qsTr("Nobody")])
            }
            SettingRow {
                objectName: "row_deleteHistory"
                rowStyle: "subscreen"
                label: qsTr("Delete play history")
                onConfirmed: sectionItem.view.confirm(qsTr("Delete the play history?\nThe play time of every software will be deleted."),
                                                   qsTr("Delete"), () => Library.deleteHistory())
            }
        }
    }
    Component {
        id: notifications
        Column {
            YesNoRow { rowStyle: "subscreen"; label: qsTr("Friend requests"); key: "profile/notifyRequests" }
            YesNoRow { rowStyle: "subscreen"; label: qsTr("Online users"); key: "profile/notifyOnline" }
            YesNoRow { rowStyle: "subscreen"; label: qsTr("Notify when friends come online"); key: "notifications/friends" }
            YesNoRow { rowStyle: "subscreen"; label: qsTr("Invitation notifications"); key: "profile/notifyInvites" }
            YesNoRow { rowStyle: "subscreen"; label: qsTr("Voice chat notifications"); key: "profile/notifyVoice" }
        }
    }
    Component {
        id: friends
        Column {
            Item {
                width: parent.width; height: 56
                Text {
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("User ID: ") + User.userId
                    color: Theme.text; font.pixelSize: 19
                }
            }
            SettingRow {
                rowStyle: "subscreen"
                label: qsTr("Who can see if you are online?")
                value: ({ friends: qsTr("All friends"), best: qsTr("Best friends"), nobody: qsTr("Nobody") })[Settings.value("profile/onlineVisible", Settings.revision)] ?? ""
                onConfirmed: sectionItem.whoCanSeeOption("profile/onlineVisible", label, ["friends", "best", "nobody"],
                                                [qsTr("All friends"), qsTr("Best friends"), qsTr("Nobody")])
            }
            YesNoRow { label: qsTr("Receive friend requests"); key: "profile/receiveRequests" }
            SettingRow {
                rowStyle: "subscreen"
                label: qsTr("Friend notification settings")
                onConfirmed: sectionItem.view.openSubscreen(qsTr("Friend notifications"), notifications)
            }
            SettingRow {
                objectName: "row_newId"
                // With the online service, the ID is the vault key: changing it would lose the
                // friends.
                visible: !Social.vaultExists
                rowStyle: "subscreen"
                label: qsTr("Issue a new user ID")
                onConfirmed: sectionItem.view.confirm(qsTr("Issue a new user ID?\nThe current ID will stop working and you won't be able to get another ID for 30 days."),
                                                   qsTr("Issue"), () => User.issueNewId())
            }
        }
    }
}
