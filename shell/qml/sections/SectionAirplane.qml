import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property bool airplane: Settings.value("airplane", Settings.revision)

    SettingRow {
        objectName: "row_airplane"
        label: qsTr("Airplane mode")
        value: sectionItem.airplane ? qsTr("Yes") : qsTr("No")
        note: qsTr("All wireless communication, such as Wi-Fi and Bluetooth, will be turned off.")
        onConfirmed: {
            const turnOn = !sectionItem.airplane
            Settings.set("airplane", turnOn)
            Networks.enableWifi(!turnOn)
            Bluetooth.turnOn(!turnOn)
        }
    }
    GroupTitle {
        visible: sectionItem.airplane && (Networks.wifiAvailable || Bluetooth.isAvailable)
        caption: qsTr("During airplane mode")
    }
    SettingRow {
        visible: sectionItem.airplane && Networks.wifiAvailable
        label: "Wi-Fi"
        value: Networks.wifiEnabled ? qsTr("Yes") : qsTr("No")
        onConfirmed: Networks.enableWifi(!Networks.wifiEnabled)
    }
    SettingRow {
        visible: sectionItem.airplane && Bluetooth.isAvailable
        label: "Bluetooth"
        value: Bluetooth.isOn ? qsTr("Yes") : qsTr("No")
        onConfirmed: Bluetooth.turnOn(!Bluetooth.isOn)
    }
}
