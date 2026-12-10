import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    PreferenceRow {
        objectName: "row_automaticSleep"
        view: sectionItem.view
        label: qsTr("Automatic")
        key: "sleep/automatic"
        options: [qsTr("1 minute"), qsTr("3 minutes"), qsTr("5 minutes"), qsTr("10 minutes"), qsTr("30 minutes"), qsTr("1 hour"), qsTr("Never")]
        values: [1, 3, 5, 10, 30, 60, 0]
        panelNote: qsTr("Idle time before sleep mode turns on.")
    }
    YesNoRow {
        label: qsTr("Sleep while playing media")
        key: "sleep/duringMedia"
        note: qsTr("Keeps automatic sleep mode from turning on during videos. The device will sleep after four hours.")
    }
    YesNoRow {
        visible: SystemState.batteryPresent
        label: qsTr("Wake when the charger is unplugged")
        key: "sleep/charger"
    }
}
