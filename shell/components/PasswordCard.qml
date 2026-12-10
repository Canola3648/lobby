// Cartão de senha (estilo do iOS): pedidos do polkit e a entrada no Serviço
// online. Aparece por cima de qualquer tela; senha errada faz o cartão
// balançar e limpa o campo (quem usa chama errou()).
import QtQuick
import Lobby.Shell

Rectangle {
    id: passwordCard
    objectName: "passwordCard"
    anchors.fill: parent
    color: Theme.veil

    property string title: qsTr("Administrator password")
    property string message: ""
    property string instruction: ""
    property string question: qsTr("Enter the administrator password.")
    property string cancelText: qsTr("Cancel")
    property string errorText: qsTr("Incorrect password. Try again.")
    property bool checking: false
    signal sent(string password)
    signal cancelled()
    function clearAll() {
        field.caption = ""
        error.visible = false
        FocusEngine.select(field)
    }
    function missed(caption) {
        field.caption = ""
        error.text = caption || passwordCard.errorText
        error.visible = true
        balance.restart()
        FocusEngine.select(field)
    }

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = card
        Qt.callLater(() => { if (FocusEngine.scope === card) FocusEngine.select(field) })
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    function send() {
        if (field.caption === "" || checking) return
        sent(field.caption)
    }
    Connections {
        target: Input
        enabled: !Keyboard.isOpen
        function onActionFired(action) {
            if (action === Input.Back) passwordCard.cancelled()
            else if (action === Input.Plus) passwordCard.send()
        }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true }

    Rectangle {
        id: card
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: offset
        property real offset: 0
        width: 520
        height: column.height + 1
        radius: 14
        color: Theme.card

        SequentialAnimation {
            id: balance
            NumberAnimation { target: card; property: "offset"; to: -18; duration: 50 }
            NumberAnimation { target: card; property: "offset"; to: 18; duration: 70 }
            NumberAnimation { target: card; property: "offset"; to: -12; duration: 70 }
            NumberAnimation { target: card; property: "offset"; to: 8; duration: 60 }
            NumberAnimation { target: card; property: "offset"; to: 0; duration: 50 }
        }

        Column {
            id: column
            width: parent.width
            Column {
                x: 32; width: parent.width - 64
                topPadding: 28; bottomPadding: 22
                spacing: 10
                Text {
                    width: parent.width
                    text: passwordCard.title
                    color: Theme.text
                    font { pixelSize: 21; weight: Font.Medium }
                    horizontalAlignment: Text.AlignHCenter
                }
                Text {
                    width: parent.width
                    text: passwordCard.message
                    visible: text !== ""
                    color: Theme.softText
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Text {
                    width: parent.width
                    text: passwordCard.instruction
                    visible: text !== ""
                    color: Theme.secondaryText
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                }
                Item { width: 1; height: 4 }
                InputField {
                    id: field
                    objectName: "adminPasswordField"
                    width: parent.width
                    password: true
                    max: 128
                    question: passwordCard.question
                    onEdited: error.visible = false
                }
                Text {
                    id: error
                    visible: false
                    width: parent.width
                    text: passwordCard.errorText
                    color: Theme.error
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divider }
            Row {
                width: parent.width; height: 58
                Button {
                    objectName: "cancelPasswordButton"
                    width: parent.width / 2
                    caption: passwordCard.cancelText
                    onConfirmed: passwordCard.cancelled()
                }
                Button {
                    objectName: "passwordOkButton"
                    width: parent.width / 2
                    caption: passwordCard.checking ? qsTr("Checking...") : "OK"
                    bold: true
                    isEnabled: field.caption !== "" && !passwordCard.checking
                    onConfirmed: passwordCard.send()
                }
            }
        }
    }

    component Button: FocusableArea {
        id: b
        property string caption: ""
        property bool bold: false
        height: parent.height
        opacity: isEnabled ? 1 : 0.5
        Rectangle {
            anchors.fill: parent
            color: b.selected ? Theme.selected : "transparent"
            border { color: b.selected ? Theme.accent : "transparent"; width: 3 }
        }
        Text {
            anchors.centerIn: parent
            text: b.caption
            color: Theme.accent
            font { pixelSize: 18; weight: b.bold ? Font.DemiBold : Font.Normal }
        }
    }
}
