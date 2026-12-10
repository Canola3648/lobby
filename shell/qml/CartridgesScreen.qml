// Digital cartridges (mockup): all installed games and apps, not only the 12 on
// Home, as square cartridges. A starts (asks who will use it), + opens the
// Software options, Y changes the order (recent use or name). "Can't find a
// software?" explains where the cartridges come from.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "cartridgesScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal back()
    signal startGame(int idx)    // index in Library.games
    signal openOptions(int idx)

    // False with a dialog, the Options or "Who will use" on top.
    property bool isActive: true
    property bool byName: false
    property bool helpOpen: false
    readonly property var cartridges: {
        const list = Library.games.map((j, i) => Object.assign({ idx: i }, j))
        return byName ? list.sort((a, b) => a.name.localeCompare(b.name)) : list
    }
    property string currentId: ""
    readonly property var current: cartridges.find(c => c.id === currentId) ?? null

    function select(id) {
        for (let i = 0; i < grid.count; ++i)
            if (grid.itemAt(i).cartridge.id === id) { FocusEngine.select(grid.itemAt(i)); return }
        if (grid.count > 0) FocusEngine.select(grid.itemAt(0))
        else FocusEngine.select(helpButton)
    }
    Component.onCompleted: {
        FocusEngine.scope = content
        select("")
    }
    // The list changed (order, game installed or removed): stays on the same
    // cartridge.
    onCartridgesChanged: Qt.callLater(() => select(currentId))

    Connections {
        target: Input
        enabled: view.isActive && !view.helpOpen && !Input.cardOpen
        function onActionFired(action) {
            if (action === Input.Back) view.back()
            else if (action === Input.ActionY) view.byName = !view.byName
            else if (action === Input.Plus && view.current && FocusEngine.current && FocusEngine.current.cartridge !== undefined)
                view.openOptions(view.current.idx)
        }
    }

    Item {
        x: 28; width: parent.width - 56; height: 72
        Icon {
            id: icon
            x: 16; anchors.verticalCenter: parent.verticalCenter
            width: 28; height: 28
            sourceSize: Qt.size(56, 56)
            source: "qrc:/lblaunch/icons/cartridges.svg"
        }
        Text {
            anchors { left: icon.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
            text: qsTr("Digital cartridges")
            color: Theme.text
            font { pixelSize: 22; weight: Font.Medium }
        }
        Row {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            spacing: 10
            Text { anchors.verticalCenter: parent.verticalCenter; text: User.nickname; color: Theme.text; font.pixelSize: 15 }
            Avatar { size: 32 }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
    }

    Item {
        id: content
        anchors.fill: parent

        Text {
            objectName: "summary"
            x: 120; y: 72 + 18
            text: (view.byName ? qsTr("Name (A–Z)") : qsTr("Most recently used")) + qsTr("  |  All (") + view.cartridges.length + ")"
            color: Theme.softText
            font.pixelSize: 14
        }

        Flickable {
            id: flick
            x: 120; y: 72 + 52; width: parent.width - 240; height: 2 * (150 + 18) + 40
            contentHeight: visualGrid.height + 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Behavior on contentY { NumberAnimation { duration: 120 } }
            Grid {
                id: visualGrid
                y: 4
                columns: 6; spacing: 18
                Repeater {
                    id: grid
                    model: view.cartridges
                    FocusableArea {
                        id: card
                        required property var modelData
                        required property int index
                        readonly property var cartridge: modelData
                        objectName: "cartridge" + index
                        width: 150; height: 150
                        onSelectedChanged: if (selected) {
                            view.currentId = modelData.id
                            if (y < flick.contentY) flick.contentY = y
                            else if (y + height + 8 > flick.contentY + flick.height) flick.contentY = y + height + 8 - flick.height
                        }
                        onConfirmed: view.startGame(modelData.idx)
                        Rectangle {
                            anchors.fill: parent
                            color: card.modelData.colorValue
                            Image {
                                anchors.centerIn: parent
                                width: 96; height: 96
                                visible: card.modelData.icon !== ""
                                source: card.modelData.icon
                                sourceSize: Qt.size(192, 192)
                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                            }
                            Text {
                                visible: card.modelData.icon === ""
                                anchors.centerIn: parent
                                width: parent.width - 20
                                horizontalAlignment: Text.AlignHCenter
                                text: card.modelData.name
                                color: "white"
                                font { pixelSize: 18; weight: Font.Bold }
                                wrapMode: Text.WordWrap
                                maximumLineCount: 3
                                elide: Text.ElideRight
                            }
                        }
                        // Game open right now.
                        Rectangle {
                            visible: card.modelData.id === Execution.activeId
                            anchors { left: parent.left; bottom: parent.bottom; margins: 6 }
                            width: inUse.width + 16; height: 22; radius: 11
                            color: Theme.accent
                            Text { id: inUse; anchors.centerIn: parent; text: qsTr("In use"); color: Theme.background; font { pixelSize: 12; weight: Font.Bold } }
                        }
                        Rectangle {
                            anchors.fill: parent; anchors.margins: -4
                            color: "transparent"
                            border { color: card.selected ? Theme.accent : "transparent"; width: 4 }
                        }
                    }
                }
            }
        }

        Text {
            objectName: "cartridgeName"
            x: 120; y: flick.y + Math.min(flick.height, visualGrid.height + 4) + 14
            text: view.current && FocusEngine.current && FocusEngine.current.cartridge !== undefined ? view.current.name : ""
            color: Theme.accent
            font.pixelSize: 16
        }
        Text {
            visible: view.cartridges.length === 0
            anchors { horizontalCenter: parent.horizontalCenter }
            y: 260
            text: qsTr("No games or apps installed.")
            color: Theme.secondaryText
            font.pixelSize: 18
        }

        FocusableArea {
            id: helpButton
            objectName: "helpButton"
            anchors.horizontalCenter: parent.horizontalCenter
            y: flick.y + flick.height + 70
            width: helpText.width + 80; height: 48
            onConfirmed: view.helpOpen = true
            Rectangle {
                anchors.fill: parent
                color: helpButton.selected ? Theme.selected : "transparent"
                border { color: helpButton.selected ? Theme.accent : Theme.text; width: helpButton.selected ? 3 : 2 }
            }
            Text { id: helpText; anchors.centerIn: parent; text: qsTr("Can't find a software?"); color: Theme.text; font.pixelSize: 16 }
        }
    }

    Footer {
        hints: FocusEngine.current && FocusEngine.current.cartridge !== undefined
               ? [{ btn: "+", caption: qsTr("Options") }, { btn: "Y", caption: qsTr("Sort") }, { btn: "B", caption: qsTr("Back") },
                  { btn: "A", caption: view.current && view.current.id === Execution.activeId ? qsTr("Continue") : qsTr("Start") }]
               : [{ btn: "Y", caption: qsTr("Sort") }, { btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
    }

    Loader {
        anchors.fill: parent
        active: view.helpOpen
        z: 7
        sourceComponent: ConfirmationDialog {
            caption: qsTr("Cartridges are the games and apps installed on the system that present themselves as a game ")
                   + qsTr("(category Game or Emulator in the .desktop file).\n\n")
                   + qsTr("To show up here, install the game with apt, Flatpak or Steam. Your own game shows up ")
                   + qsTr("when you create a .desktop shortcut in ~/.local/share/applications.")
            okText: ""
            onOk: view.helpOpen = false
            onCancel: view.helpOpen = false
        }
    }
}
