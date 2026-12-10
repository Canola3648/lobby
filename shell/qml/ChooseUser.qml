// "Quem vai usar o software?": aparece sempre que um jogo ou app é aberto.
// Painel embaixo, com a Home desfocada por cima. Cartão grande do usuário
// e um "+" que leva para Configurações > Usuários.
import QtQuick
import Lobby.Shell

Item {
    id: choice
    objectName: "chooseUser"
    anchors.fill: parent

    signal chosen()
    signal addUser()
    signal close()

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = panel
        Qt.callLater(() => { if (FocusEngine.scope === panel) FocusEngine.select(userCard) })
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    Connections {
        target: Input
        enabled: !Input.cardOpen && !Keyboard.isOpen
        function onActionFired(action) { if (action === Input.Back) choice.close() }
    }

    // Clicar na parte de cima (a Home desfocada) também volta.
    MouseArea {
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: panel.top }
        acceptedButtons: Qt.AllButtons
        onClicked: choice.close()
    }

    Rectangle {
        id: panel
        objectName: "chooseUserPanel"
        y: parent.height - height
        width: parent.width; height: 402
        color: Theme.panel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.RightButton; onClicked: choice.close() }
        NumberAnimation on y { from: choice.height; to: choice.height - 402; duration: 160; easing.type: Easing.OutCubic }

        Text {
            x: 70; y: 0; height: 72
            verticalAlignment: Text.AlignVCenter
            text: qsTr("Who will use the software?")
            color: Theme.text
            font.pixelSize: 24
        }
        Rectangle { x: 30; y: 72; width: parent.width - 60; height: 1; color: Theme.line }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 100
            spacing: 34
            FocusableArea {
                id: userCard
                objectName: "userCard"
                width: 156; height: 202
                onConfirmed: choice.chosen()
                Rectangle {
                    anchors.fill: parent
                    color: Theme.lightPanel
                    border { color: userCard.selected ? Theme.accent : "transparent"; width: 4 }
                    Avatar {
                        x: 6; y: 6
                        size: 144
                        round: false
                    }
                    Rectangle {
                        x: 6; y: 150; width: 144; height: 46
                        color: Theme.selected
                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 12
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            text: User.nickname
                            color: Theme.text
                            font.pixelSize: 19
                        }
                    }
                }
            }
            FocusableArea {
                id: plusButton
                objectName: "addUser"
                anchors.verticalCenter: parent.verticalCenter
                width: 64; height: 64
                onConfirmed: choice.addUser()
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: plusButton.selected ? Theme.selected : "transparent"
                    border { color: plusButton.selected ? Theme.accent : Theme.softText; width: plusButton.selected ? 4 : 2 }
                }
                Rectangle { anchors.centerIn: parent; width: 26; height: 4; radius: 2; color: Theme.softText }
                Rectangle { anchors.centerIn: parent; width: 4; height: 26; radius: 2; color: Theme.softText }
            }
        }

        Footer {
            hints: [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
        }
    }
}
