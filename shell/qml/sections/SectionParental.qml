import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    SettingRow {
        label: qsTr("Set up parental controls")
        note: qsTr("Restrict which games and apps can be opened on this device.")
        onConfirmed: sectionItem.view.notify(qsTr("Parental controls will work together with the game library, which is still being built."))
    }
}
