import QtQuick
import Lobby.Shell

Column {
    property var view
    YesNoRow {
        objectName: "row_sleepLock"
        label: qsTr("Lock in sleep mode")
        key: "lock/onSleep"
        note: qsTr("Locks the screen so you have to press the same button three times to leave sleep mode.")
    }
}
