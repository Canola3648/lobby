// Software options (+ with a game selected on Home). Large panel on top of the
// blurred Home: header with icon, name, version and origin; categories on the
// left and the content on the right. Only what makes sense on Linux: package
// and version, update through the system, per-game gamescope, delete the
// software (the saved data stays) and where the saved data is.
import QtQuick
import Lobby.Shell

Item {
    id: options
    objectName: "gameOptions"
    anchors.fill: parent

    required property var game     // { id, name, icon, color }
    signal close()
    signal notify(string caption)

    property var details: ({})
    property bool loading: true
    property string category: "info"
    property string updateResult: ""
    property bool confirmingDelete: false
    property bool deleting: false
    property int gamescopeRevision: 0

    readonly property var categories: [
        { id: "info", name: qsTr("Software information") },
        { id: "refresh", name: qsTr("Update") },
        { id: "manage", name: qsTr("Manage software") },
        { id: "savedData", name: qsTr("Saved data") }
    ]
    readonly property var dividers: [1, 3]
    readonly property bool isPackage: (details.package ?? "") !== ""

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = panel
        Qt.callLater(() => { if (FocusEngine.scope === panel) FocusEngine.select(menu.itemAt(0).area) })
        Library.loadDetails(game.id)
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    Connections {
        target: Library
        function onDetailsReady(id, d) { if (id === options.game.id) { options.details = d; options.loading = false } }
        function onUninstallDone(id, ok, message) {
            if (id !== options.game.id) return
            options.deleting = false
            if (message !== "") options.notify(message)
            if (ok) options.close()
        }
    }
    Connections {
        target: Input
        enabled: !Input.cardOpen && !Keyboard.isOpen && !options.confirmingDelete
        function onActionFired(action) {
            if (action !== Input.Back) return
            // On the right rows, B goes back to the category; on the menu, it
            // closes.
            if (FocusEngine.current && options.inside(FocusEngine.current, content)) FocusEngine.select(menu.itemAt(options.categoryIndex()).area)
            else options.close()
        }
    }
    function categoryIndex() { return categories.findIndex(c => c.id === category) }
    function inside(item, ancestor) {
        for (let p = item; p; p = p.parent) if (p === ancestor) return true
        return false
    }

    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: options.close() }

    Rectangle {
        id: panel
        objectName: "gameOptionsPanel"
        x: 120; width: 1040; height: parent.height
        color: Theme.panel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) options.close() } }

        // --- Header
        // ---------------------------------------------------------------
        Rectangle {
            id: gameIcon
            x: 60; y: 18; width: 100; height: 100
            color: options.game.colorValue ?? Theme.lightPanel
            Image {
                anchors.centerIn: parent
                width: 72; height: 72
                sourceSize: Qt.size(144, 144)
                fillMode: Image.PreserveAspectFit
                source: options.game.icon ?? ""
            }
        }
        Column {
            anchors { left: gameIcon.right; leftMargin: 22; verticalCenter: gameIcon.verticalCenter }
            spacing: 6
            Text {
                objectName: "optionsName"
                text: options.game.name
                color: Theme.text
                font.pixelSize: 28
            }
            Row {
                spacing: 14
                Text {
                    text: options.loading ? qsTr("Reading information…")
                                            : (options.details.version ? qsTr("Version: ") + options.details.version : qsTr("Unknown version"))
                    color: Theme.softText
                    font.pixelSize: 16
                }
                Rectangle { width: 1; height: 18; color: Theme.line; visible: !options.loading }
                Text {
                    visible: !options.loading
                    text: options.details.origin ?? ""
                    color: Theme.softText
                    font.pixelSize: 16
                }
            }
        }
        Rectangle { x: 30; y: 130; width: parent.width - 60; height: 1; color: Theme.text; opacity: 0.6 }

        // --- Categorias ------------------------------------------------------
        Rectangle {
            x: 30; y: 131; width: 330; height: parent.height - 131 - 72
            color: Theme.sideMenu
            opacity: 0.6
        }
        Column {
            x: 52; y: 156
            width: 290
            Repeater {
                id: menu
                model: options.categories
                Column {
                    id: input
                    required property var modelData
                    required property int index
                    readonly property FocusableArea area: item
                    width: 290
                    FocusableArea {
                        id: item
                        objectName: "category_" + input.modelData.id
                        width: 290; height: 62
                        readonly property bool current: options.category === input.modelData.id
                        onSelectedChanged: if (selected) { options.category = input.modelData.id; options.updateResult = "" }
                        Rectangle {
                            anchors.fill: parent
                            color: item.current ? Theme.selected : "transparent"
                            border { color: item.selected ? Theme.accent : "transparent"; width: 4 }
                        }
                        // Side bar of the open one.
                        Rectangle { x: 12; width: 4; height: parent.height - 20; anchors.verticalCenter: parent.verticalCenter; color: Theme.accent; visible: item.current }
                        Text {
                            x: 26; width: parent.width - 36
                            anchors.verticalCenter: parent.verticalCenter
                            text: input.modelData.name
                            color: item.current ? Theme.accent : Theme.text
                            font.pixelSize: 19
                            wrapMode: Text.WordWrap
                        }
                    }
                    Item {
                        visible: options.dividers.indexOf(input.index) >= 0 && input.index < options.categories.length - 1
                        width: 290; height: 25
                        Rectangle { x: 6; y: 12; width: 278; height: 1; color: Theme.divider }
                    }
                }
            }
        }

        // --- Content
        // --------------------------------------------------------------
        Item {
            id: content
            objectName: "optionsContent"
            x: 400; y: 160; width: 560; height: parent.height - y - 80

            Text {
                anchors.centerIn: parent
                visible: options.loading
                text: qsTr("Reading information…")
                color: Theme.softText
                font.pixelSize: 17
            }

            // Information
            Column {
                visible: options.category === "info" && !options.loading
                width: parent.width
                Repeater {
                    model: [
                        [qsTr("Source"), options.details.origin ?? ""],
                        [qsTr("Package"), options.details.package || "—"],
                        [qsTr("Version"), options.details.version || "—"],
                        [qsTr("Command"), options.details.command ?? ""],
                        [qsTr("Shortcut"), options.details.file ?? ""]
                    ]
                    Item {
                        required property var modelData
                        width: content.width; height: Math.max(62, infoValue.implicitHeight + 28)
                        Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                        Text {
                            x: 14; anchors.verticalCenter: parent.verticalCenter
                            text: modelData[0]
                            color: Theme.text
                            font.pixelSize: 19
                        }
                        Text {
                            id: infoValue
                            anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter }
                            width: parent.width - 170
                            horizontalAlignment: Text.AlignRight
                            text: modelData[1]
                            color: Theme.softText
                            font.pixelSize: 15
                            wrapMode: Text.WrapAnywhere
                            maximumLineCount: 2
                            elide: Text.ElideMiddle
                        }
                    }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
            }

            // Atualizar
            Column {
                visible: options.category === "refresh" && !options.loading
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                OptionItem {
                    objectName: "option_update"
                    caption: qsTr("Check for updates")
                    onConfirmed: {
                        const d = options.details
                        if (!options.isPackage)
                            options.updateResult = d.origin === "Steam" ? qsTr("This software is updated through Steam.")
                                                      : d.origin === "Flatpak" ? qsTr("This software is updated through Flatpak.")
                                                      : qsTr("Could not tell where this software came from.")
                        else if (d.candidate && d.candidate !== d.version)
                            options.updateResult = qsTr("There is a new version (") + d.candidate + qsTr("). It will be installed with the next system update.")
                        else
                            options.updateResult = qsTr("This software is already up to date.")
                    }
                }
                Description {
                    caption: options.updateResult !== "" ? options.updateResult
                           : qsTr("Games installed by the system are updated together with it. Here you can check whether a new version exists.")
                    accent: options.updateResult !== ""
                }
            }

            // Gerenciar
            Column {
                visible: options.category === "manage" && !options.loading
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                OptionItem {
                    objectName: "option_gamescope"
                    caption: qsTr("Open with gamescope")
                    value: options.gamescopeRevision >= 0 && Library.usesGamescope(options.game.id) ? qsTr("Yes") : qsTr("No")
                    isEnabled: Library.gamescopeInstalled()
                    onConfirmed: {
                        Library.setGamescope(options.game.id, !Library.usesGamescope(options.game.id))
                        options.gamescopeRevision++
                    }
                }
                Description {
                    caption: Library.gamescopeInstalled()
                           ? qsTr("Opens this game inside gamescope (image scaling and frame limit). Use it only if the game has display problems.")
                           : qsTr("gamescope is not installed on this device.")
                }
                Item { width: 1; height: 18 }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                OptionItem {
                    objectName: "option_delete"
                    caption: options.deleting ? qsTr("Deleting…") : qsTr("Delete the software")
                    isEnabled: options.isPackage && !options.deleting && Execution.activeId !== options.game.id
                    onConfirmed: options.confirmingDelete = true
                }
                Description {
                    caption: Execution.activeId === options.game.id ? qsTr("Close the software before deleting it.")
                           : options.isPackage ? qsTr("Saved data will not be deleted. To use the software again, you will have to install it again. Asks for the administrator password.")
                           : qsTr("This software did not come from a system package and cannot be deleted here.")
                }
            }

            // Dados salvos
            Column {
                visible: options.category === "savedData" && !options.loading
                width: parent.width
                spacing: 0
                Text {
                    width: parent.width
                    text: qsTr("Saved data lives in each user's home folder on this device.")
                    color: Theme.text
                    font.pixelSize: 19
                    wrapMode: Text.WordWrap
                    bottomPadding: 22
                }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                Item {
                    width: parent.width; height: 84
                    Avatar { x: 12; anchors.verticalCenter: parent.verticalCenter; size: 60 }
                    Column {
                        x: 88; anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 100
                        spacing: 4
                        Text { text: User.nickname; color: Theme.text; font.pixelSize: 20 }
                        Row {
                            spacing: 6
                            Rectangle {
                                width: 18; height: 18; radius: 9
                                anchors.verticalCenter: parent.verticalCenter
                                color: (options.details.dataFolder ?? "") !== "" ? Theme.accent : Theme.disabledText
                                Text { anchors.centerIn: parent; text: (options.details.dataFolder ?? "") !== "" ? "✓" : "–"; color: Theme.panel; font { pixelSize: 13; weight: Font.Bold } }
                            }
                            Text {
                                objectName: "dataState"
                                text: (options.details.dataFolder ?? "") !== "" ? qsTr("There is saved data on this device") : qsTr("No saved data found")
                                color: Theme.softText
                                font.pixelSize: 16
                            }
                        }
                        Text {
                            visible: (options.details.dataFolder ?? "") !== ""
                            width: parent.width
                            text: options.details.dataFolder ?? ""
                            color: Theme.secondaryText
                            font.pixelSize: 13
                            elide: Text.ElideMiddle
                        }
                    }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
            }
        }

        Footer {
            hints: [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
        }
    }

    Loader {
        anchors.fill: parent
        active: options.confirmingDelete
        sourceComponent: ConfirmationDialog {
            caption: qsTr("Delete ") + options.game.name + "?"
            subtitle: qsTr("Saved data will be kept.")
            image: options.game.icon ?? ""
            imageColor: options.game.colorValue ?? Theme.lightPanel
            okText: qsTr("Delete")
            onOk: { options.confirmingDelete = false; options.deleting = true; Library.uninstall(options.game.id, options.details.package) }
            onCancel: options.confirmingDelete = false
        }
    }

    // Row that takes the selection, with an optional value on the right.
    component OptionItem: FocusableArea {
        id: row
        property string caption: ""
        property string value: ""
        width: content.width; height: 64
        opacity: isEnabled ? 1 : 0.45
        Rectangle {
            anchors.fill: parent
            color: row.selected ? Theme.selected : "transparent"
            border { color: row.selected ? Theme.accent : "transparent"; width: 4 }
        }
        Text { x: 16; anchors.verticalCenter: parent.verticalCenter; text: row.caption; color: Theme.text; font.pixelSize: 21 }
        Text {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            text: row.value; color: Theme.accent; font.pixelSize: 18
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.weakLine; visible: !row.selected }
    }
    component Description: Text {
        property string caption: ""
        property bool accent: false
        width: content.width
        leftPadding: 18; rightPadding: 18; topPadding: 14; bottomPadding: 14
        text: caption
        color: accent ? Theme.text : Theme.softText
        font.pixelSize: 16
        lineHeight: 1.2
        wrapMode: Text.WordWrap
    }
}
