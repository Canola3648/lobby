// Subtela do apelido (Página do usuário).
import QtQuick
import Lobby.Shell

Column {
    id: page
    property var view
    spacing: 18
    InputField {
        id: field
        objectName: "nicknameField"
        width: parent.width
        label: qsTr("Nickname")
        caption: User.nickname
        max: 20
        question: qsTr("Enter the nickname.")
    }
    DialogButton {
        objectName: "saveNickname"
        width: 280
        primary: true
        caption: qsTr("Save")
        isEnabled: field.caption.trim() !== ""
        onConfirmed: { User.nickname = field.caption.trim(); page.view.closeSubscreen() }
    }
}
