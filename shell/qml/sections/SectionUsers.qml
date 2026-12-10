import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    Component.onCompleted: Users.refresh()

    function actions(u) {
        if (u.self) { view.notify("Este é o seu usuário. Para mudar apelido, ícone ou senha, use a Página do usuário."); return }
        view.choose(u.name, ["Remover e manter os arquivos", "Remover e apagar os arquivos"], -1, (i) => {
            const deleteItem = i === 1
            Qt.callLater(() => view.confirm("Remover o usuário " + u.name + "?"
                                              + (deleteItem ? "\nA pasta pessoal e todos os arquivos dele serão apagados." : ""),
                                              "Remover", () => Users.unregister(u.uid, deleteItem)))
        })
    }
    Connections {
        target: Users
        function onDone(ok, message) {
            if (ok && sectionItem.view.subscreenCount > 0) sectionItem.view.closeSubscreen()
            sectionItem.view.notify(message)
        }
    }

    Repeater {
        model: Users.list
        SettingRow {
            required property var modelData
            label: modelData.name + (modelData.name !== modelData.login ? "  (" + modelData.login + ")" : "")
            value: modelData.self ? "Você" : modelData.admin ? "Administrador" : ""
            onConfirmed: sectionItem.actions(modelData)
        }
    }
    SettingRow {
        objectName: "row_addUser"
        label: "Adicionar um usuário"
        note: Users.isAvailable ? "Cada usuário tem a própria pasta, perfil e configurações."
                                  : "Para criar usuários aqui, instale o pacote accountsservice."
        isEnabled: Users.isAvailable
        onConfirmed: sectionItem.view.openSubscreen(label, newOne)
    }

    Component {
        id: newOne
        Column {
            id: page
            spacing: 14
            property bool admin: false
            property string error: ""
            function suggestLogin(n) {
                return n.normalize("NFD").replace(/[̀-ͯ]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "").slice(0, 32)
            }
            InputField {
                id: name
                width: parent.width
                label: "Nome"
                max: 40
                question: "Insira o nome."
                onEdited: login.caption = page.suggestLogin(caption)
            }
            InputField {
                id: login
                width: parent.width
                label: "Login (usado para entrar no sistema)"
                max: 32
                question: "Insira o login."
            }
            InputField {
                id: password
                width: parent.width
                label: "Senha"
                password: true
                max: 64
            }
            InputField {
                id: confirms
                width: parent.width
                label: "Confirme a senha"
                password: true
                max: 64
                question: "Insira a senha de novo."
            }
            SettingRow {
                rowStyle: "subscreen"
                label: "Administrador"
                value: page.admin ? "Sim" : "Não"
                onConfirmed: page.admin = !page.admin
            }
            Text {
                visible: page.error !== ""
                width: parent.width
                text: page.error
                color: Theme.error
                font.pixelSize: 15
                wrapMode: Text.WordWrap
            }
            DialogButton {
                width: 280
                primary: true
                caption: Users.busy ? "Criando..." : "Criar usuário"
                isEnabled: !Users.busy
                onConfirmed: {
                    if (!Users.validLogin(login.caption)) page.error = "O login deve começar com letra e ter só letras minúsculas, números, - ou _."
                    else if (password.caption.length < 4) page.error = "A senha precisa ter pelo menos 4 caracteres."
                    else if (password.caption !== confirms.caption) page.error = "As senhas não são iguais."
                    else { page.error = ""; Users.create(login.caption, name.caption, password.caption, page.admin) }
                }
            }
        }
    }
}
