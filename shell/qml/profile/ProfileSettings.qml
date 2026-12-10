// Configurações de usuário: perfil, histórico de jogo, amigos e ajuda.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property string noService: "O Serviço online ainda não existe. Esta opção vai funcionar quando ele estiver disponível."

    function whoCanSeeOption(key, title, options) {
        view.choose(title, options, Math.max(0, options.indexOf(Settings.value(key))),
                      (i) => Settings.set(key, options[i]))
    }

    GroupTitle { caption: "Configurações de perfil" }
    SettingRow {
        objectName: "row_nickname"
        label: "Apelido"; value: User.nickname
        onConfirmed: sectionItem.view.openSubscreen(label, editNickname)
    }
    SettingRow {
        objectName: "row_editIcon"
        label: "Editar ícone"
        onConfirmed: sectionItem.view.openSubscreen(label, editIcon)
    }
    SettingRow {
        objectName: "row_history"
        label: "Configurações do histórico de jogo"
        onConfirmed: sectionItem.view.openSubscreen(label, history)
    }
    GroupTitle { caption: "Configurações de amigos" }
    SettingRow {
        objectName: "row_friends"
        label: "Configurações de amigos"
        onConfirmed: sectionItem.view.openSubscreen(label, friends)
    }
    SettingRow { label: "Gerenciar lista de usuários bloqueados"; onConfirmed: sectionItem.view.notify("Nenhum usuário bloqueado.") }
    GroupTitle { caption: "Galeria" }
    SettingRow { label: "Publicações em redes sociais"; onConfirmed: sectionItem.view.notify(sectionItem.noService) }

    Component { id: editNickname; EditNickname { view: sectionItem.view } }
    Component { id: editIcon; SectionAvatar { view: sectionItem.view } }
    Component {
        id: history
        Column {
            SettingRow {
                rowStyle: "subscreen"
                label: "Quem pode ver o seu histórico de jogo?"
                value: Settings.value("profile/historyVisible", Settings.revision)
                onConfirmed: sectionItem.whoCanSeeOption("profile/historyVisible", label,
                                                ["Todos os usuários", "Amigos", "Melhores amigos", "Nenhum"])
            }
            SettingRow {
                objectName: "row_deleteHistory"
                rowStyle: "subscreen"
                label: "Apagar histórico de jogo"
                onConfirmed: sectionItem.view.confirm("Apagar o histórico de jogo?\nO tempo de jogo de todos os softwares será apagado.",
                                                   "Apagar", () => Library.deleteHistory())
            }
        }
    }
    Component {
        id: notifications
        Column {
            YesNoRow { rowStyle: "subscreen"; label: "Solicitações de amizade"; key: "profile/notifyRequests" }
            YesNoRow { rowStyle: "subscreen"; label: "Usuários online"; key: "profile/notifyOnline" }
            YesNoRow { rowStyle: "subscreen"; label: "Notificar quando amigos estiverem online"; key: "notifications/friends" }
            YesNoRow { rowStyle: "subscreen"; label: "Notificações de convites"; key: "profile/notifyInvites" }
            YesNoRow { rowStyle: "subscreen"; label: "Notificações de conversa por voz"; key: "profile/notifyVoice" }
        }
    }
    Component {
        id: friends
        Column {
            Item {
                width: parent.width; height: 56
                Text {
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    text: "ID do usuário: " + User.userId
                    color: Theme.text; font.pixelSize: 19
                }
            }
            SettingRow {
                rowStyle: "subscreen"
                label: "Quem pode ver se você está online?"
                value: Settings.value("profile/onlineVisible", Settings.revision)
                onConfirmed: sectionItem.whoCanSeeOption("profile/onlineVisible", label, ["Todos os amigos", "Melhores amigos", "Nenhum"])
            }
            YesNoRow { label: "Receber solicitações de amizade"; key: "profile/receiveRequests" }
            SettingRow {
                rowStyle: "subscreen"
                label: "Configurações das notificações de amigos"
                onConfirmed: sectionItem.view.openSubscreen("Notificações de amigos", notifications)
            }
            SettingRow {
                objectName: "row_newId"
                // Com o Serviço online, o ID é a chave do cofre: trocar seria perder os amigos.
                visible: !Social.vaultExists
                rowStyle: "subscreen"
                label: "Emitir novo ID do usuário"
                onConfirmed: sectionItem.view.confirm("Emitir um novo ID do usuário?\nO ID atual deixará de funcionar e não será possível receber outro ID por 30 dias.",
                                                   "Emitir", () => User.issueNewId())
            }
        }
    }
}
