import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property bool airplane: Settings.value("airplane", Settings.revision)

    SettingRow {
        objectName: "row_airplane"
        label: "Modo avião"
        value: sectionItem.airplane ? "Sim" : "Não"
        note: "Todas as comunicações sem fio, como Wi-Fi e Bluetooth, serão desativadas."
        onConfirmed: {
            const turnOn = !sectionItem.airplane
            Settings.set("airplane", turnOn)
            Networks.enableWifi(!turnOn)
            Bluetooth.turnOn(!turnOn)
        }
    }
    GroupTitle {
        visible: sectionItem.airplane && (Networks.wifiAvailable || Bluetooth.isAvailable)
        caption: "Durante o modo avião"
    }
    SettingRow {
        visible: sectionItem.airplane && Networks.wifiAvailable
        label: "Wi-Fi"
        value: Networks.wifiEnabled ? "Sim" : "Não"
        onConfirmed: Networks.enableWifi(!Networks.wifiEnabled)
    }
    SettingRow {
        visible: sectionItem.airplane && Bluetooth.isAvailable
        label: "Bluetooth"
        value: Bluetooth.isOn ? "Sim" : "Não"
        onConfirmed: Bluetooth.turnOn(!Bluetooth.isOn)
    }
}
