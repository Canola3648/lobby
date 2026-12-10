// Página do usuário (mockup: tela dividida, como as Configurações). Perfil,
// histórico de jogo e as seções de amigos, que ficam prontas para quando
// existir o Serviço online.
import QtQuick
import Lobby.Shell

SettingsScreen {
    objectName: "userScreen"
    title: "Página de " + User.nickname
    withAvatar: true
    prefix: "profile/Profile"
    sections: [
        { id: "profile", name: "Perfil" },
        { id: "friends", name: "Lista de amigos" },
        { id: "conversations", name: "Conversas" },
        { id: "popular", name: "Populares" },
        { id: "invites", name: "Convites para jogar online" },
        { id: "suggestions", name: "Sugestões de amizade" },
        { id: "addFriend", name: "Adicionar amigo" },
        { id: "settings", name: "Configurações de usuário" }
    ]
    dividers: [0, 6]
}
