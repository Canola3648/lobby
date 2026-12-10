import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property var pairedDevices: Bluetooth.devices.filter(d => d.paired && d.type === "audio")

    function actions(d) {
        const options = [d.connected ? qsTr("Disconnect") : qsTr("Connect"), qsTr("Forget this device")]
        view.choose(d.name, options, -1, (i) => {
            if (i === 0) d.connected ? Bluetooth.disconnectFrom(d.path) : Bluetooth.connectTo(d.path)
            else view.confirm(qsTr("Forget ") + d.name + qsTr("?\nTo use it again, you will have to pair it again."), qsTr("Forget"),
                                () => Bluetooth.forget(d.path))
        })
    }
    Connections {
        target: Bluetooth
        function onOperationDone(ok, message) { if (!ok) sectionItem.view.notify(message) }
    }

    Message {
        visible: !Bluetooth.isAvailable
        caption: qsTr("No Bluetooth adapter was found on this device.")
    }
    SettingRow {
        visible: Bluetooth.isAvailable
        label: "Bluetooth"
        value: Bluetooth.isOn ? qsTr("Yes") : qsTr("No")
        onConfirmed: Bluetooth.turnOn(!Bluetooth.isOn)
    }
    SettingRow {
        visible: Bluetooth.isAvailable
        label: qsTr("Pair device")
        note: qsTr("Put the headphones or speaker in pairing mode. Bluetooth audio can be used together with wireless controllers. Bluetooth microphones are not supported.")
        onConfirmed: { Bluetooth.search(); sectionItem.view.openSubscreen(qsTr("Pair device"), searchPage) }
    }
    GroupTitle { visible: Bluetooth.isAvailable && sectionItem.pairedDevices.length > 0; caption: qsTr("Paired devices") }
    Repeater {
        model: Bluetooth.isAvailable ? sectionItem.pairedDevices : []
        SettingRow {
            required property var modelData
            label: modelData.name
            value: Bluetooth.busy ? "..." : modelData.connected ? qsTr("Connected") : ""
            onConfirmed: sectionItem.actions(modelData)
        }
    }

    Component {
        id: searchPage
        Column {
            readonly property var found: Bluetooth.devices.filter(d => !d.paired && d.type === "audio")
            Component.onDestruction: Bluetooth.stopSearching()
            Connections {
                target: Bluetooth
                function onOperationDone(ok, message) { if (ok) sectionItem.view.closeSubscreen() }
            }
            Text {
                width: parent.width; height: 44
                leftPadding: 18
                verticalAlignment: Text.AlignVCenter
                text: Bluetooth.busy ? qsTr("Connecting...") : Bluetooth.searching ? qsTr("Searching for devices...") : qsTr("Search finished.")
                color: Theme.softText
                font.pixelSize: 16
            }
            Repeater {
                model: parent.found
                SettingRow {
                    required property var modelData
                    rowStyle: "subscreen"
                    label: modelData.name
                    isEnabled: !Bluetooth.busy
                    onConfirmed: Bluetooth.connectTo(modelData.path)
                }
            }
            SettingRow {
                rowStyle: "subscreen"
                label: qsTr("Search again")
                visible: !Bluetooth.searching
                onConfirmed: Bluetooth.search()
            }
        }
    }
}
