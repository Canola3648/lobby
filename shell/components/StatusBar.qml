// Time, network and battery (top right of Home and of the lock screen).
import QtQuick
import Lobby.Shell

Row {
    id: barColor
    spacing: 18

    Text {
        objectName: "time"
        anchors.verticalCenter: parent.verticalCenter
        text: SystemState.time
        color: Theme.text
        font { pixelSize: 18; weight: Font.Medium }
    }

    Icon {
        objectName: "network"
        anchors.verticalCenter: parent.verticalCenter
        width: 22; height: 18
        sourceSize: Qt.size(44, 36)
        source: {
            const base = "qrc:/lblaunch/icons/"
            if (SystemState.network === SystemState.Cable) return base + "cable.svg"
            if (SystemState.network === SystemState.NoNetwork) return base + "no-network.svg"
            const s = SystemState.wifiSignal
            // Signal 0 = unknown (reading without NetworkManager): shows full.
            return base + (s === 0 || s >= 67 ? "wifi-3.svg" : s >= 34 ? "wifi-2.svg" : "wifi-1.svg")
        }
    }

    Row {
        objectName: "battery"
        visible: SystemState.batteryPresent
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: SystemState.battery + "%"
            color: Theme.text
            font { pixelSize: 18; weight: Font.Medium }
        }
        Item {
            anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 16
            Rectangle {
                x: 1; y: 1; width: 25; height: 14; radius: 3
                color: "transparent"
                border { color: Theme.text; width: 2 }
            }
            Rectangle {
                x: 4; y: 4; height: 8; radius: 1
                width: Math.max(1, Math.round(19 * SystemState.battery / 100))
                color: SystemState.battery <= 15 && !SystemState.loading ? "#FF6B5E" : Theme.text
            }
            Rectangle { x: 27; y: 5; width: 2.5; height: 6; radius: 1; color: Theme.text }
        }
    }
}
