// Settings > Internet: "Internet settings" (registered and found networks),
// "Test connection" and the connection status as a table.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property string connection: SystemState.network === SystemState.Cable ? qsTr("Wired connection")
                                    : SystemState.network === SystemState.Wifi ? qsTr("Wi-Fi connection") : qsTr("Not connected")
    property string chosenNetwork: ""

    function signalIcon(sig) {
        const base = "qrc:/lblaunch/icons/"
        return base + (sig >= 67 ? "wifi-3.svg" : sig >= 34 ? "wifi-2.svg" : sig > 0 ? "wifi-1.svg" : "wifi-0.svg")
    }

    function chooseNetwork(r) {
        if (Networks.connecting) return
        if (r.connected) {
            view.choose(r.ssid, [qsTr("Disconnect"), qsTr("Forget this network")], -1, (i) => {
                if (i === 0) Networks.disconnectFrom()
                else view.confirm(qsTr("Forget the network ") + r.ssid + "?", qsTr("Forget"), () => Networks.forget(r.ssid))
            })
        } else if (r.saved) {
            const near = r.inRange !== false
            view.choose(r.ssid, near ? [qsTr("Connect to this network"), qsTr("Forget this network")] : [qsTr("Forget this network")], -1, (i) => {
                if (near && i === 0) Networks.connectTo(r.ssid, "")
                else view.confirm(qsTr("Forget the network ") + r.ssid + "?", qsTr("Forget"), () => Networks.forget(r.ssid))
            }, near ? "" : qsTr("This network is out of range right now."))
        } else if (!r.supported) {
            view.notify(qsTr("%1 networks are not supported by Lobby yet.").arg(r.security))
        } else if (!r.secured) {
            Networks.connectTo(r.ssid, "")
        } else {
            // Password through the on-screen keyboard; OK connects.
            chosenNetwork = r.ssid
            networkPasswordField.caption = ""
            Keyboard.open(networkPasswordField)
        }
    }

    // Invisible field the on-screen keyboard edits (the password never shows in the
    // list).
    InputField {
        id: networkPasswordField
        objectName: "networkPasswordField"
        visible: false
        password: true
        max: 63
        question: sectionItem.chosenNetwork + qsTr("\nEnter the password.")
        onEdited: if (caption !== "") { Networks.connectTo(sectionItem.chosenNetwork, caption); caption = "" }
    }

    SettingRow {
        objectName: "row_internetSettings"
        label: qsTr("Internet settings")
        onConfirmed: { Networks.search(); sectionItem.view.openSubscreen(label, wifi) }
    }
    SettingRow {
        objectName: "row_test"
        label: qsTr("Test connection")
        onConfirmed: { ConnectionTest.launch(); sectionItem.view.openSubscreen(qsTr("Connection test"), test) }
    }
    Connections {
        target: Networks
        function onConnectionDone(ok, message) { sectionItem.view.notify(message) }
    }

    Item { width: 1; height: 22 }
    // The whole block can be selected: this way the controller scrolls to the
    // end of the table (read only, A does nothing).
    FocusableArea {
        id: currentState
        objectName: "connectionState"
        width: parent.width
        height: table.height
        Column {
            id: table
            width: parent.width
            TableRow {
                objectName: "info_connection"
                title: true
                shaded: true
                label: qsTr("Connection status")
                value: sectionItem.connection
            }
            Column {
                x: 40; width: parent.width - 40
                readonly property bool wifi: SystemState.network === SystemState.Wifi
                readonly property var savedData: [
                    { r: qsTr("MAC address"), v: Internet.macAddress },
                    { r: qsTr("Wireless network"), v: wifi ? SystemState.networkName : "" },
                    { r: qsTr("Security"), v: wifi ? (Networks.currentSecurity === "Open" ? qsTr("Unsecured") : Networks.currentSecurity) : "" },
                    { r: qsTr("Frequency band"), v: wifi ? (Networks.wifiDetails.bandOf ?? "") : "" },
                    { r: qsTr("Channel"), v: wifi && Networks.wifiDetails.channel ? String(Networks.wifiDetails.channel) : "" },
                    { r: qsTr("Signal strength"), v: wifi && Networks.wifiDetails.sig !== undefined ? "sig" : "" },
                    { r: qsTr("IP address"), v: Internet.ipAddress },
                    { r: qsTr("Subnet mask"), v: Internet.mask },
                    { r: "Gateway", v: Internet.gateway },
                    { r: qsTr("Primary DNS"), v: Internet.primaryDns },
                    { r: qsTr("Secondary DNS"), v: Internet.secondaryDns }
                ].filter(d => d.v !== "")
                Repeater {
                    model: parent.savedData
                    TableRow {
                        required property var modelData
                        required property int index
                        objectName: "info_" + modelData.r
                        shaded: index % 2 === 0
                        label: modelData.r
                        value: modelData.v === "sig" ? "" : modelData.v
                        icon: modelData.v === "sig" ? sectionItem.signalIcon(Networks.wifiDetails.sig) : ""
                    }
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            visible: currentState.selected
            border { color: Theme.accent; width: 3 }
        }
    }

    // A network in the list: signal and lock icons; the circle with the check
    // mark, outside the row, marks the network in use.
    component NetworkRow: Item {
        id: item
        property var network: ({})
        property bool cable: false
        property bool inUse: cable ? SystemState.network === SystemState.Cable : network.connected === true
        signal chosen()
        width: parent ? parent.width : 920
        height: networkRow.height
        SettingRow {
            id: networkRow
            objectName: item.cable ? "network_cable" : "network_" + item.network.ssid
            width: parent.width - 64
            rowStyle: "subscreen"
            label: item.cable ? qsTr("Wired connection") : item.network.ssid
            isEnabled: !Networks.connecting
            onConfirmed: item.chosen()
            Row {
                visible: !item.cable
                spacing: 16
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: item.network.inRange !== false
                    width: 26; height: 21
                    sourceSize: Qt.size(52, 42)
                    source: sectionItem.signalIcon(item.network.sig ?? 0)
                }
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: item.network.secured === true ? 1 : 0 // keeps the place: the signal icons stay aligned
                    width: 17; height: 21
                    sourceSize: Qt.size(34, 42)
                    source: "qrc:/lblaunch/icons/lock.svg"
                }
            }
        }
        Rectangle {
            objectName: "inUse"
            visible: item.inUse
            x: networkRow.width + 20; anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 30; radius: 15
            color: Theme.accent
            Text {
                anchors.centerIn: parent
                text: "✓"
                color: Theme.background
                font { pixelSize: 18; weight: Font.Bold }
            }
        }
    }

    // Internet settings: registered (saved) and found networks.
    Component {
        id: wifi
        Column {
            id: wifiList
            readonly property var hints: Networks.wifiAvailable
                ? [{ btn: "Y", caption: qsTr("Update") }, { btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
                : [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
            function trigger(action) {
                if (action !== Input.ActionY || !Networks.wifiAvailable) return false
                Networks.search()
                return true
            }
            readonly property var found: Networks.wifiEnabled ? Networks.networks.filter(r => !r.saved) : []

            Message {
                visible: !Networks.wifiAvailable || !Networks.wifiEnabled
                caption: !Networks.wifiAvailable
                       ? qsTr("No Wi-Fi card was found. The wired connection sets itself up when you plug in the cable.")
                       : qsTr("Wi-Fi is off (airplane mode).")
            }
            SettingRow {
                visible: Networks.wifiAvailable && !Networks.wifiEnabled
                width: parent.width - 64
                rowStyle: "subscreen"
                label: qsTr("Turn on Wi-Fi")
                onConfirmed: Networks.enableWifi(true)
            }
            GroupTitle { caption: qsTr("Saved networks") }
            Repeater {
                model: Networks.wifiEnabled ? Networks.savedNetworks : []
                NetworkRow {
                    required property var modelData
                    network: modelData
                    onChosen: sectionItem.chooseNetwork(modelData)
                }
            }
            NetworkRow {
                cable: true
                onChosen: sectionItem.view.notify(SystemState.network === SystemState.Cable
                    ? qsTr("Connected by cable. The wired connection sets itself up.")
                    : qsTr("No network cable connected. When you plug in the cable, the connection sets itself up."))
            }
            Item { width: 1; height: 18; visible: Networks.wifiAvailable && Networks.wifiEnabled }
            GroupTitle { visible: Networks.wifiAvailable && Networks.wifiEnabled; caption: qsTr("Networks found") }
            Repeater {
                model: wifiList.found
                NetworkRow {
                    required property var modelData
                    network: modelData
                    onChosen: sectionItem.chooseNetwork(modelData)
                }
            }
            Text {
                visible: Networks.wifiAvailable && Networks.wifiEnabled && wifiList.found.length === 0
                x: 18; height: 56
                verticalAlignment: Text.AlignVCenter
                text: qsTr("Searching for networks...")
                color: Theme.secondaryText
                font.pixelSize: 17
            }
        }
    }

    // Connection test: steps as a table, with the indicator while measuring.
    Component {
        id: test
        Column {
            readonly property var hints: [{ btn: "B", caption: qsTr("Back") }]
            Component.onDestruction: ConnectionTest.cancel()
            Item { width: 1; height: 36 }
            Text {
                objectName: "testState"
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: ConnectionTest.done ? qsTr("The connection test is complete.")
                                             : qsTr("Testing the connection...\nPlease wait.")
                color: ConnectionTest.done ? Theme.accent : Theme.text
                font.pixelSize: 24
                lineHeight: 1.2
            }
            Item { width: 1; height: 44 }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 700
                readonly property var tableRows: [
                    { r: qsTr("Network"), v: SystemState.network === SystemState.Wifi ? SystemState.networkName
                                  : SystemState.network === SystemState.Cable ? qsTr("Wired connection") : "-" },
                    { r: qsTr("Internet connection"), v: ConnectionTest.connection },
                    { r: qsTr("Global IP address"), v: ConnectionTest.ipGlobal },
                    { r: qsTr("NAT type"), v: ConnectionTest.natType },
                    { r: qsTr("Download speed"), v: ConnectionTest.download },
                    { r: qsTr("Upload speed"), v: ConnectionTest.upload }
                ]
                Repeater {
                    model: parent.tableRows
                    TableRow {
                        required property var modelData
                        required property int index
                        objectName: "test_" + index
                        shaded: index % 2 === 0
                        label: modelData.r
                        value: modelData.v
                        loading: modelData.v === "" && ConnectionTest.isRunning
                    }
                }
            }
            Item { width: 1; height: 30 }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("Downloads in progress may make the result slower.")
                color: Theme.secondaryText
                font.pixelSize: 16
            }
        }
    }
}
