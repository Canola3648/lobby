import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    YesNoRow { objectName: "row_vibration"; label: qsTr("Controller vibration"); key: "controllers/vibration" }
    SettingRow {
        objectName: "row_testInput"
        label: qsTr("Test input devices")
        note: qsTr("Check the buttons and directional inputs of each controller, the keyboard and the mouse.")
        onConfirmed: sectionItem.view.testInput()
    }
    SettingRow {
        visible: Bluetooth.isAvailable
        label: qsTr("Disconnect controllers")
        note: qsTr("Forgets every wireless controller paired over Bluetooth.")
        onConfirmed: sectionItem.view.confirm(qsTr("All wireless controllers will be disconnected.\nTo use them again, you will have to pair them again."),
                                           qsTr("Disconnect"), () => {
            const n = Bluetooth.forgetControllers()
            sectionItem.view.notify(n === 0 ? qsTr("No paired controllers.") : n === 1 ? qsTr("1 controller disconnected.") : n + qsTr(" controllers disconnected."))
        })
    }
    SettingRow {
        objectName: "row_advanced"
        label: qsTr("Advanced options")
        onConfirmed: sectionItem.view.openSubscreen(qsTr("Advanced options"), advanced)
    }
    Component {
        id: advanced
        Column {
            PreferenceRow {
                objectName: "row_layout"
                rowStyle: "subscreen"
                view: sectionItem.view
                label: qsTr("Confirm button")
                key: "controllers/layout"
                options: [qsTr("Automatic"), qsTr("Bottom button"), qsTr("Right button")]
                values: [0, 1, 2]
                panelNote: qsTr("In automatic mode, Nintendo controllers confirm with the right button and the others with the bottom one.")
            }
            Text {
                width: parent.width
                topPadding: 8; leftPadding: 18; rightPadding: 18
                text: qsTr("Use only if a controller is recognized wrongly. In automatic mode, Nintendo controllers confirm with the right button and the others with the bottom one.")
                color: Theme.secondaryText
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }
        }
    }
}
