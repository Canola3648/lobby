// Controllers (Home shortcut; mockup: panel in the center). On the left, the
// connected controllers with each player's number; on the right, Change order,
// Find controllers (vibrates), Pair new controllers (Bluetooth) and Close.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "controllersScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal back()

    // Layers: "order" (L + R), "pair" (Bluetooth list) or "".
    property string layerItem: ""
    property var notice: null   // text of the notice dialog

    Component.onCompleted: {
        FocusEngine.scope = buttons
        FocusEngine.select(orderButton)
    }
    Component.onDestruction: if (Input.settingOrder) Input.finishOrder()

    function openLayer(name) {
        layerItem = name
        // Takes the focus off the buttons behind (otherwise A triggers them
        // again).
        if (name === "order") { FocusEngine.scope = orderLayer; Input.startOrder() }
        if (name === "sync") Bluetooth.search()
    }
    function closeLayer() {
        if (layerItem === "order") Input.finishOrder()
        if (layerItem === "sync") Bluetooth.stopSearching()
        const previous = layerItem === "order" ? orderButton : syncButton
        layerItem = ""
        // After the current event: the same A cannot trigger the button behind.
        Qt.callLater(() => { FocusEngine.scope = buttons; FocusEngine.select(previous) })
    }
    function sync() {
        if (!Bluetooth.isAvailable) { notice = qsTr("No Bluetooth adapter was found. Wired controllers work as soon as they are connected."); return }
        if (!Bluetooth.isOn) Bluetooth.turnOn(true)
        openLayer("sync")
    }

    Connections {
        target: Input
        enabled: view.layerItem === "" && view.notice === null && !Input.cardOpen
        function onActionFired(action) { if (action === Input.Back) view.back() }
    }

    // --- Painel ---------------------------------------------------------------
    Rectangle {
        id: panel
        width: 1000; height: 480
        anchors { horizontalCenter: parent.horizontalCenter; verticalCenter: parent.verticalCenter; verticalCenterOffset: -32 }
        color: Theme.lightPanel

        Item {
            x: 24; width: parent.width - 48; height: 64
            Icon {
                id: icon
                x: 12; anchors.verticalCenter: parent.verticalCenter
                width: 28; height: 28
                sourceSize: Qt.size(56, 56)
                source: "qrc:/lblaunch/icons/controllers.svg"
            }
            Text {
                anchors { left: icon.right; leftMargin: 12; verticalCenter: parent.verticalCenter }
                text: qsTr("Controllers")
                color: Theme.text
                font { pixelSize: 21; weight: Font.Medium }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
        }

        // Controles conectados.
        Item {
            id: leftArea
            x: 24; y: 64 + 24; width: parent.width - 48 - 360; height: parent.height - y - 24
            Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.line }
            ConnectedControllers {
                anchors.centerIn: parent
                width: parent.width - 40
            }
        }

        Column {
            id: buttons
            x: parent.width - 360 + 28; width: 360 - 56
            anchors.verticalCenter: leftArea.verticalCenter
            spacing: 12
            ControllersButton {
                id: orderButton
                objectName: "orderButton"
                caption: qsTr("Change controller order")
                isEnabled: Input.controllerConnected
                onConfirmed: view.openLayer("order")
            }
            ControllersButton {
                objectName: "searchButton"
                caption: qsTr("Search for controllers")
                isEnabled: Input.controllerConnected
                onConfirmed: Input.rumble()
            }
            ControllersButton {
                id: syncButton
                objectName: "syncButton"
                caption: qsTr("Pair new controllers")
                onConfirmed: view.sync()
            }
            ControllersButton {
                objectName: "closeButton"
                caption: qsTr("Close")
                onConfirmed: view.back()
            }
        }
    }

    Footer {
        hints: [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
    }

    // --- Mudar ordem ----------------------------------------------------------
    Rectangle {
        id: orderLayer
        objectName: "orderLayer"
        visible: view.layerItem === "order"
        anchors.fill: parent
        color: Theme.background
        z: 5
        MouseArea { anchors.fill: parent; hoverEnabled: true }
        Connections {
            target: Input
            enabled: view.layerItem === "order" && !Input.cardOpen
            function onActionFired(action) { if (action === Input.Back || action === Input.Confirm) view.closeLayer() }
        }
        Text {
            y: 110; width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Press L + R on the controller that will be the next player.")
            color: Theme.text
            font.pixelSize: 24
        }
        Text {
            y: 156; width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Controllers that are not pressed go to the end, in their previous order.")
            color: Theme.secondaryText
            font.pixelSize: 16
        }
        ConnectedControllers {
            anchors.centerIn: parent
            width: 1000
            noNumber: "L + R"
        }
        Footer { hints: [{ btn: "A", caption: qsTr("Done") }] }
    }

    // --- Sincronizar ----------------------------------------------------------
    Rectangle {
        id: syncLayer
        objectName: "syncLayer"
        visible: view.layerItem === "sync"
        anchors.fill: parent
        color: Theme.veil
        z: 5
        readonly property var found: Bluetooth.devices.filter(d => d.type === "controller" && !d.connected)
        onVisibleChanged: if (visible) Qt.callLater(() => { FocusEngine.scope = syncList; FocusEngine.selectInitial() })
        MouseArea { anchors.fill: parent; hoverEnabled: true }
        Connections {
            target: Input
            enabled: view.layerItem === "sync" && view.notice === null && !Input.cardOpen
            function onActionFired(action) { if (action === Input.Back) view.closeLayer() }
        }
        Connections {
            target: Bluetooth
            enabled: view.layerItem === "sync"
            function onOperationDone(ok, message) {
                if (ok) view.closeLayer()
                else view.notice = message
            }
        }
        Rectangle {
            width: 760; height: 520
            anchors.centerIn: parent
            color: Theme.card
            Column {
                x: 40; y: 32; width: parent.width - 80
                spacing: 10
                Text { text: qsTr("Pair new controllers"); color: Theme.text; font.pixelSize: 22 }
                Text {
                    width: parent.width
                    text: qsTr("Put the controller in pairing mode (usually by holding the sync button until the light blinks). ")
                          + qsTr("Wired controllers work as soon as they are connected.")
                    color: Theme.secondaryText
                    font.pixelSize: 15
                    wrapMode: Text.WordWrap
                }
                Text {
                    topPadding: 8
                    text: Bluetooth.busy ? qsTr("Connecting...") : Bluetooth.searching ? qsTr("Searching for controllers...") : qsTr("Search finished.")
                    color: Theme.softText
                    font.pixelSize: 16
                }
                Column {
                    id: syncList
                    width: parent.width
                    Repeater {
                        model: view.layerItem === "sync" ? syncLayer.found : []
                        SettingRow {
                            required property var modelData
                            label: modelData.name
                            value: modelData.paired ? qsTr("Paired") : ""
                            isEnabled: !Bluetooth.busy
                            onConfirmed: Bluetooth.connectTo(modelData.path)
                        }
                    }
                    SettingRow {
                        label: qsTr("Search again")
                        visible: !Bluetooth.searching
                        onConfirmed: Bluetooth.search()
                    }
                }
            }
        }
        Footer { hints: [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: qsTr("Connect") }] }
    }

    Loader {
        anchors.fill: parent
        active: view.notice !== null
        z: 7
        sourceComponent: ConfirmationDialog {
            caption: view.notice
            okText: ""
            onOk: view.notice = null
            onCancel: view.notice = null
        }
    }

    // --- Componentes ----------------------------------------------------------
    component ControllersButton: FocusableArea {
        id: btn
        property string caption
        width: parent.width; height: 54
        opacity: isEnabled ? 1 : 0.45
        Rectangle {
            anchors.fill: parent
            color: btn.selected ? Theme.background : "transparent"
            border { color: btn.selected ? Theme.accent : "transparent"; width: 3 }
        }
        Text {
            x: 14; anchors.verticalCenter: parent.verticalCenter
            text: btn.caption
            color: Theme.accent
            font.pixelSize: 16
        }
    }

    // The controllers side by side, with the silhouette and the player number.
    component ConnectedControllers: Item {
        id: connected
        property string noNumber: ""
        height: 220
        Row {
            anchors.centerIn: parent
            spacing: 28
            visible: Input.controllers.length > 0
            Repeater {
                model: Input.controllers
                Column {
                    objectName: "controller_" + modelData.id
                    required property var modelData
                    spacing: 10
                    width: 150
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 44; height: 44; radius: 22
                        color: modelData.player > 0 ? Theme.accent : "transparent"
                        border { color: modelData.player > 0 ? Theme.accent : Theme.disabledText; width: 2 }
                        Text {
                            objectName: "playerNumber"
                            anchors.centerIn: parent
                            text: modelData.player > 0 ? "P" + modelData.player : connected.noNumber
                            color: modelData.player > 0 ? Theme.background : Theme.secondaryText
                            font { pixelSize: modelData.player > 0 ? 17 : 11; weight: Font.Bold }
                        }
                    }
                    Icon {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 112; height: 64
                        sourceSize: Qt.size(224, 128)
                        source: "qrc:/lblaunch/devices/" + (modelData.family === "generic" ? "xbox" : modelData.family) + ".svg"
                    }
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.name
                        color: Theme.softText
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                }
            }
        }
        Column {
            anchors.centerIn: parent
            visible: Input.controllers.length === 0
            spacing: 14
            Icon {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 112; height: 64
                sourceSize: Qt.size(224, 128)
                source: "qrc:/lblaunch/devices/keyboard.svg"
            }
            Text {
                objectName: "noControllers"
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("No controller connected. The keyboard and mouse still work.")
                color: Theme.secondaryText
                font.pixelSize: 14
            }
        }
    }
}
