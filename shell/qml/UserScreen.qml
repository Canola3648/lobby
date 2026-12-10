// User page (mockup: split screen, like Settings). Profile, play history and
// the friend sections, ready for when the online service exists.
import QtQuick
import Lobby.Shell

SettingsScreen {
    objectName: "userScreen"
    title: qsTr("Page of ") + User.nickname
    withAvatar: true
    prefix: "profile/Profile"
    sections: [
        { id: "profile", name: qsTr("Profile") },
        { id: "friends", name: qsTr("Friend list") },
        { id: "conversations", name: qsTr("Conversations") },
        { id: "popular", name: qsTr("Popular") },
        { id: "invites", name: qsTr("Invitations to play online") },
        { id: "suggestions", name: qsTr("Friend suggestions") },
        { id: "addFriend", name: qsTr("Add friend") },
        { id: "settings", name: qsTr("User settings") }
    ]
    dividers: [0, 6]
}
