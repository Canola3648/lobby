// Página do usuário (mockup: tela dividida, como as Configurações). Perfil,
// histórico de jogo e as seções de amigos, que ficam prontas para quando
// existir o Serviço online.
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
