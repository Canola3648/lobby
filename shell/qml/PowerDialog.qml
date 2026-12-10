// Diálogo do atalho Energia: modo repouso (vai para a tela de bloqueio),
// e embaixo Reiniciar e Desligar o computador (logind).
import QtQuick
import Lobby.Shell

Rectangle {
    id: dialog
    objectName: "powerDialog"
    anchors.fill: parent
    color: Theme.veil

    signal close()
    signal sleepMode()

    property QtObject previousScope: null
    property FocusableArea previousSelection: null

    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = card
        Qt.callLater(() => { if (FocusEngine.scope === card) FocusEngine.select(dialog.sleepButton) })
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }

    Connections {
        target: Input
        function onActionFired(action) { if (action === Input.Back) dialog.close() }
    }
    // Clique fora do cartão fecha.
    TapHandler { onTapped: dialog.close() }

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: 560
        height: column.height
        color: Theme.card
        TapHandler {} // não deixa o clique atravessar

        Column {
            id: column
            width: parent.width
            Item {
                width: parent.width; height: texts.height + 48
                Column {
                    id: texts
                    x: 32; y: 28; width: parent.width - 64
                    spacing: 8
                    Text {
                        width: parent.width
                        text: qsTr("Turn on sleep mode?")
                        color: Theme.text
                        font.pixelSize: 19
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        width: parent.width
                        text: qsTr("To leave sleep mode, press the Home button. Sleep mode can also be turned on from the quick settings (hold the Home button).")
                        color: Theme.softText
                        font.pixelSize: 14
                        lineHeight: 1.15
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divider }
            Row {
                width: parent.width
                height: 62
                Repeater {
                    model: [
                        { name: qsTr("Back"), id: "back" },
                        { name: qsTr("Sleep mode"), id: "sleep" }
                    ]
                    FocusableArea {
                        id: option
                        required property var modelData
                        objectName: "option_" + modelData.id
                        width: parent.width / 2; height: parent.height
                        Component.onCompleted: if (modelData.id === "sleep") dialog.sleepButton = option
                        onConfirmed: modelData.id === "sleep" ? dialog.sleepMode() : dialog.close()
                        Rectangle {
                            anchors.fill: parent
                            color: option.selected ? Theme.selected : "transparent"
                            border { color: option.selected ? Theme.accent : "transparent"; width: 3 }
                        }
                        Text {
                            anchors.centerIn: parent
                            text: option.modelData.name
                            color: Theme.accent
                            font.pixelSize: 18
                        }
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divider }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                height: 52
                spacing: 16
                Repeater {
                    model: [
                        { name: qsTr("Restart"), id: "restart" },
                        { name: qsTr("Power off"), id: "powerOff" }
                    ]
                    FocusableArea {
                        id: power
                        required property var modelData
                        objectName: "option_" + modelData.id
                        width: 150; height: 40
                        anchors.verticalCenter: parent.verticalCenter
                        onConfirmed: {
                            if (modelData.id === "powerOff") SystemState.powerOffComputer()
                            else SystemState.restartComputer()
                            dialog.close()
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: height / 2
                            color: power.selected ? Theme.selected : "transparent"
                            border { color: power.selected ? Theme.accent : "transparent"; width: 3 }
                        }
                        Text {
                            anchors.centerIn: parent
                            text: power.modelData.name
                            color: power.selected ? Theme.text : Theme.softText
                            font.pixelSize: 15
                        }
                    }
                }
            }
            Item { width: 1; height: 6 }
        }
    }

    property FocusableArea sleepButton: null
}
