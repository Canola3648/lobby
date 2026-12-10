import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    SettingRow {
        objectName: "row_health"
        label: qsTr("Health and safety information")
        onConfirmed: sectionItem.view.openSubscreen(label, health)
    }
    SettingRow {
        objectName: "row_errors"
        label: qsTr("Error history")
        onConfirmed: sectionItem.view.openSubscreen(label, errors)
    }

    Component {
        id: health
        Column {
            spacing: 18
            Repeater {
                model: [
                    qsTr("Take a 10 to 15 minute break every hour of play, even if you don't feel you need it."),
                    qsTr("Play in a well-lit room and keep a comfortable distance from the screen."),
                    qsTr("If you feel tired, or have pain in your hands, wrists or eyes, dizziness or nausea, stop playing and rest."),
                    qsTr("Some people may have seizures when seeing flashing lights. If you or anyone in your family has a history of epilepsy, see a doctor before playing."),
                    qsTr("Use headphones at a moderate volume to protect your hearing.")
                ]
                Text {
                    required property string modelData
                    width: 920
                    text: modelData
                    color: Theme.text
                    font.pixelSize: 18
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
            }
            // Precisa de um item selecionável para a página ter foco.
            SettingRow { rowStyle: "subscreen"; label: qsTr("Got it"); onConfirmed: sectionItem.view.closeSubscreen() }
        }
    }
    Component {
        id: errors
        Column {
            readonly property var list: Settings.errorsHistory()
            Message {
                visible: parent.list.length === 0
                caption: qsTr("No errors recorded.")
            }
            Repeater {
                model: parent.list
                SettingRow {
                    required property string modelData
                    rowStyle: "subscreen"
                    label: modelData
                    onConfirmed: sectionItem.view.notify(modelData)
                }
            }
        }
    }
}
