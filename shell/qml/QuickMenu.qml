// Quick menu: shows when holding Home, on any screen (also on top of the game). Time and battery at
// the top; sleep mode, brightness, volume, performance profile (when the system has it) and
// airplane mode. B, Home or clicking outside closes it (Home is handled in Main).
import QtQuick
import Lobby.Shell

Item {
    id: menu
    objectName: "quickMenu"
    anchors.fill: parent

    signal close()
    signal sleepMode()

    readonly property bool airplane: Settings.value("airplane", Settings.revision)

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = panel
        Qt.callLater(() => { if (FocusEngine.scope === panel) FocusEngine.select(sleepRow) })
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    Connections {
        target: Input
        enabled: !Input.cardOpen && !Keyboard.isOpen
        function onActionFired(action) {
            if (action === Input.Back) menu.close()  // Home stays with Main
        }
    }

    // Veil: clicking outside closes it.
    Rectangle {
        anchors.fill: parent
        color: Theme.veil
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: menu.close() }
    }

    Rectangle {
        id: panel
        objectName: "quickMenuPanel"
        width: 440; height: parent.height
        color: Theme.panel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) menu.close() } }
        NumberAnimation on x { from: -440; to: 0; duration: 140; easing.type: Easing.OutCubic }

        Column {
            id: topBar
            x: 32; y: 32
            width: parent.width - 64
            spacing: 4
            Text {
                objectName: "quickMenuTime"
                text: SystemState.time
                color: Theme.text
                font { pixelSize: 44; weight: Font.Light }
            }
            Text {
                text: SystemState.batteryPresent
                      ? qsTr("Battery ") + SystemState.battery + "%" + (SystemState.loading ? qsTr(" · charging") : "")
                      : qsTr("Plugged in")
                color: Theme.softText
                font.pixelSize: 16
            }
        }
        Rectangle { x: 32; y: topBar.y + topBar.height + 20; width: parent.width - 64; height: 1; color: Theme.line }

        Column {
            x: 16; y: topBar.y + topBar.height + 36
            width: parent.width - 32
            SettingRow {
                id: sleepRow
                objectName: "quick_sleep"
                label: qsTr("Sleep mode")
                onConfirmed: menu.sleepMode()
            }
            SliderRow {
                objectName: "quick_brightness"
                label: qsTr("Screen brightness")
                trackWidth: 180
                value: Brightness.value
                onChange: (v) => Brightness.set(v)
            }
            SliderRow {
                objectName: "quick_volume"
                visible: Audio.isAvailable
                label: "Volume"
                trackWidth: 180
                value: Audio.volume
                onChange: (v) => Audio.setVolume(v)
            }
            // Power profile (power-profiles-daemon): A moves to the next one.
            SettingRow {
                objectName: "quick_performance"
                visible: Performance.isAvailable
                isEnabled: Performance.isAvailable
                label: qsTr("Performance")
                value: Performance.profileName
                onConfirmed: Performance.next()
            }
            SettingRow {
                objectName: "quick_airplane"
                label: qsTr("Airplane mode")
                value: menu.airplane ? qsTr("Yes") : qsTr("No")
                onConfirmed: {
                    const turnOn = !menu.airplane
                    Settings.set("airplane", turnOn)
                    Networks.enableWifi(!turnOn)
                    Bluetooth.turnOn(!turnOn)
                }
            }
        }

        Footer {
            hints: [{ btn: "B", caption: qsTr("Close") }, { btn: "A", caption: "OK" }]
        }
    }
}
