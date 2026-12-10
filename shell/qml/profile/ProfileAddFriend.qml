// Adicionar amigo (Serviço online, TermChat). Sem servidor não há busca: os
// amigos trocam o ID completo (tc1:...). Pelo controle, o jeito fácil é por
// arquivo: "Salvar o meu ID em Downloads" e "Adicionar de um arquivo".
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property bool isOpen: Social.currentState !== "noService" && Social.currentState !== "locked"
    readonly property var received: Social.requests.filter(p => p.currentState === "pending_in")
    readonly property var sent: Social.requests.filter(p => p.currentState === "pending_out")
    readonly property string comingSoon: "Ainda não disponível. Por enquanto, troque o ID com o amigo (por arquivo ou digitando)."

    OfflineNotice { visible: !sectionItem.isOpen }

    Column {
        width: parent.width
        visible: sectionItem.isOpen
        SettingRow {
            objectName: "receivedRow"
            label: "Solicitações de amizade recebidas"
            value: sectionItem.received.length > 0 ? String(sectionItem.received.length) : ""
            onConfirmed: sectionItem.received.length > 0 ? sectionItem.view.openSubscreen(label, receivedPage)
                                                     : sectionItem.view.notify("Nenhuma solicitação recebida.")
        }
        SettingRow {
            objectName: "myIdRow"
            label: "Salvar o meu ID em Downloads"
            note: Social.myId !== "" ? "Seu ID: " + Social.myId.slice(0, 24) + "..."
                                      : "O ID aparece quando a conexão com a rede Tor terminar."
            onConfirmed: {
                const file = Social.exportMyId()
                sectionItem.view.notify(file !== "" ? "Salvo em Downloads:\n" + file.split("/").pop() + "\n\nMande este arquivo para o seu amigo. Ele escolhe \"Adicionar de um arquivo\"."
                                                 : "O seu ID ainda não está pronto. Espere ficar Online.")
            }
        }
        SettingRow {
            objectName: "fileRow"
            label: "Adicionar de um arquivo em Downloads"
            onConfirmed: {
                const ids = Social.idsInDownloads()
                if (ids.length === 0) {
                    sectionItem.view.notify("Nenhum arquivo com ID na pasta Downloads.\nPeça ao seu amigo o arquivo \"ID do Lobby\" e coloque em Downloads.")
                    return
                }
                sectionItem.view.choose("Adicionar de um arquivo", ids.map(i => i.name + "  (" + i.file + ")"), -1, (i) => {
                    Social.addFriend(ids[i].id, ids[i].name)
                    sectionItem.view.notify("Solicitação de amizade enviada para " + ids[i].name + ".")
                })
            }
        }
        SettingRow {
            objectName: "rowById"
            label: "Adicionar digitando o ID"
            onConfirmed: sectionItem.view.openSubscreen(label, byIdPage)
        }
        SettingRow { label: "Procurar usuários próximos"; onConfirmed: sectionItem.view.notify(sectionItem.comingSoon) }
        SettingRow {
            objectName: "sentRow"
            label: "Solicitações de amizade enviadas"
            value: sectionItem.sent.length > 0 ? String(sectionItem.sent.length) : ""
            onConfirmed: sectionItem.sent.length > 0 ? sectionItem.view.openSubscreen(label, sentPage)
                                                    : sectionItem.view.notify("Nenhuma solicitação enviada.")
        }
    }

    // Recebidas: A escolhe aceitar ou recusar.
    Component {
        id: receivedPage
        Column {
            Repeater {
                model: sectionItem.received
                FriendRow {
                    required property var modelData
                    friendInfo: modelData
                    detail: "Quer ser seu amigo"
                    onConfirmed: sectionItem.view.choose(modelData.name, ["Aceitar", "Recusar"], 0, (i) => {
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
                    detail: "Esperando resposta"
                    onConfirmed: sectionItem.view.confirm("Cancelar a solicitação para " + modelData.name + "?", "Cancelar solicitação", () => {
                        Social.unregister(modelData.id)
                        if (sectionItem.sent.length <= 1) sectionItem.view.closeSubscreen()
                    })
                }
            }
        }
    }
    // Digitar o ID (teclado físico ou da tela) e o nome do amigo.
    Component {
        id: byIdPage
        Column {
            id: page
            spacing: 18
            InputField {
                id: idField
                objectName: "friendIdField"
                width: parent.width
                label: "ID do amigo (começa com tc1:)"
                max: 140
                question: "Insira o ID do amigo."
            }
            InputField {
                id: nameField
                objectName: "friendNameField"
                width: parent.width
                label: "Nome do amigo"
                max: 32
                question: "Insira o nome do amigo."
            }
            Text {
                visible: idField.caption !== "" && Social.extractId(idField.caption) === ""
                text: "Este ID não parece certo. Ele começa com tc1: e tem cerca de 113 letras e números."
                color: Theme.error
                font.pixelSize: 14
            }
            DialogButton {
                objectName: "sendRequest"
                width: 320
                primary: true
                caption: "Enviar solicitação"
                isEnabled: Social.extractId(idField.caption) !== "" && nameField.caption.trim() !== ""
                onConfirmed: {
                    Social.addFriend(Social.extractId(idField.caption), nameField.caption.trim())
                    sectionItem.view.closeSubscreen()
                    sectionItem.view.notify("Solicitação de amizade enviada para " + nameField.caption.trim() + ".")
                }
            }
        }
    }
}
