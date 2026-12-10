// Home: user and status at the top, fixed row of 12 tiles with Netflix-style
// scrolling, 9 round shortcuts and the footer.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "homeScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal openShortcut(string id, string name)
    signal openUser()
    signal startGame(int idx)
    signal openOptions(int idx)
    signal closeGame()

    // Installed games and apps ({id, name, icon, color}), the last used first.
    // The open game, being the last used, sits on the first tile.
    property var games: Library.games
    readonly property string runningId: Execution.activeId

    readonly property var shortcuts: [
        { id: "browser", name: "Browser" },
        { id: "news", name: qsTr("News") },
        { id: "shop", name: qsTr("Shop") },
        { id: "gallery", name: qsTr("Gallery") },
        { id: "cartridges", name: qsTr("Digital cartridges") },
        { id: "controllers", name: qsTr("Controllers") },
        { id: "shared", name: qsTr("Shared game") },
        { id: "settings", name: qsTr("System Settings") },
        { id: "power", name: qsTr("Power") }
    ]

    // Row sizes (same as the mockup). At least 12 slots; with more games, the
    // row grows by one per game.
    readonly property int minimumSpaces: 12
    readonly property int totalTiles: Math.max(minimumSpaces, games.length)
    readonly property int tileSide: 270
    readonly property int tileSpace: 14
    readonly property int rowMargin: 60
    readonly property int step: tileSide + tileSpace
    readonly property int wholeTiles: 4

    property FocusableArea lastTile: null
    // Item to select on opening (objectName), to come back from another screen
    // exactly where it left. Empty = first game.
    property string initialSelection: ""
    // Last Home item selected (Main keeps it for next time).
    signal selectionMoved(string name)
    property bool animateScroll: false
    property bool isActive: true

    readonly property FocusableArea current: FocusEngine.current
    readonly property bool selectedTile: current !== null && current.objectName.startsWith("tile")
    readonly property bool selectedShortcut: current !== null && current.objectName.startsWith("shortcut")

    Component.onCompleted: {
        FocusEngine.scope = view
        const targetItem = find(initialSelection)
        // The last game also comes back, so moving "up" from the shortcuts
        // lands on it.
        const game = find(tileSelection)
        if (game) FocusEngine.select(game)
        animateScroll = true
        FocusEngine.select(targetItem ?? game ?? row.itemAt(0) ?? null)
    }

    // Last tile selected, to restore together with the selection.
    property string tileSelection: ""

    function find(name) {
        if (!name) return null
        if (name === userButton.objectName) return userButton
        for (let i = 0; i < row.count; ++i)
            if (row.itemAt(i).objectName === name) return row.itemAt(i)
        for (let i = 0; i < shortcutsRepeater.count; ++i)
            if (shortcutsRepeater.itemAt(i).objectName === name) return shortcutsRepeater.itemAt(i)
        return null
    }

    onCurrentChanged: {
        const n = current ? current.objectName : ""
        if (!animateScroll) return // still opening: does not overwrite what Main kept
        if (n === "user" || n.startsWith("tile") || n.startsWith("shortcut_")) selectionMoved(n)
    }

    // Scrolls the minimum for the tile to fit between the left margin and the
    // 4th slot.
    function ensureItemVisible(tile) {
        const rightLimit = rowMargin + wholeTiles * tileSide + (wholeTiles - 1) * tileSpace
        let x = flick.contentX
        if (tile.x - x < rowMargin) x = tile.x - rowMargin
        else if (tile.x + tileSide - x > rightLimit) x = tile.x + tileSide - rightLimit
        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, x))
    }

    function scroll(direction) {
        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, flick.contentX + direction * step))
    }

    Connections {
        target: Input
        enabled: view.isActive
        function onActionFired(action) {
            if (action === Input.Plus && view.selectedTile && view.current.hasGame) view.openOptions(view.current.idx)
            else if (action === Input.ActionX && view.selectedTile && view.current.isRunning) view.closeGame()
        }
    }

    // Topo
    FocusableArea {
        id: userButton
        objectName: "user"
        x: 48; y: (88 - height) / 2
        width: 54; height: 54
        down: view.lastTile
        onConfirmed: view.openUser()
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border { color: userButton.selected ? Theme.accent : Theme.weakLine; width: 3 }
        }
        Avatar { anchors.centerIn: parent; size: 48 }
    }
    StatusBar {
        anchors { right: parent.right; rightMargin: 48 }
        y: (88 - height) / 2
    }

    // Name of the selected game
    Text {
        objectName: "gameName"
        x: 64; y: 96
        height: 32
        verticalAlignment: Text.AlignVCenter
        text: view.selectedTile && view.current.hasGame ? (view.games[view.current.idx]?.name ?? "") : ""
        color: Theme.accent
        font { pixelSize: 20; weight: Font.Medium }
    }

    // Row of tiles
    Flickable {
        id: flick
        objectName: "row"
        y: 134
        width: parent.width
        height: view.tileSide
        contentWidth: view.rowMargin * 2 + view.totalTiles * view.tileSide + (view.totalTiles - 1) * view.tileSpace
        contentHeight: height
        // Dragging with the finger (or the mouse) scrolls the row; a tap on a
        // tile is still a click.
        interactive: true
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        Behavior on contentX { enabled: view.animateScroll; NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }

        WheelHandler {
            onWheel: (event) => view.scroll(event.angleDelta.y > 0 || event.angleDelta.x > 0 ? -1 : 1)
        }

        Repeater {
            id: row
            model: view.totalTiles
            FocusableArea {
                id: tile
                required property int index
                readonly property int idx: index
                readonly property bool hasGame: index < view.games.length
                readonly property var game: hasGame ? view.games[index] : null
                readonly property bool isRunning: game !== null && game.id !== undefined && game.id === view.runningId
                objectName: "tile" + index
                initial: index === 0
                x: view.rowMargin + index * view.step
                width: view.tileSide; height: view.tileSide
                onSelectedChanged: if (selected) { view.lastTile = tile; view.ensureItemVisible(tile) }
                onConfirmed: if (hasGame) view.startGame(index)

                // Empty slot: selectable, but without a game.
                Rectangle {
                    anchors.fill: parent
                    visible: !tile.hasGame
                    color: Theme.isLight ? "#DCDCE0" : "#323237"
                    border { color: Theme.isLight ? "#C8C8CE" : "#3C3C42"; width: 1 }
                }
                Rectangle {
                    anchors.fill: parent
                    visible: tile.hasGame
                    color: tile.game?.colorValue ?? "transparent"
                    // Game icon in the center; without an icon, the name.
                    Image {
                        id: gameIcon
                        anchors.centerIn: parent
                        width: 150; height: 150
                        sourceSize: Qt.size(256, 256)
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        asynchronous: true
                        source: tile.game?.icon ?? ""
                        visible: status === Image.Ready
                    }
                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 32
                        visible: !gameIcon.visible
                        text: tile.game?.name ?? ""
                        color: "white"
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        font { pixelSize: 26; weight: Font.Bold }
                    }
                }
                // Game in use: avatar of who is using it and the "In use"
                // badge.
                Row {
                    objectName: "markRunning"
                    visible: tile.isRunning
                    anchors { left: parent.left; bottom: parent.bottom; margins: 14 }
                    spacing: 8
                    Avatar {
                        size: 42
                        border { color: "white"; width: 2 }
                    }
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: inUseText.implicitWidth + 28; height: 34; radius: 17
                        color: Qt.rgba(0, 0, 0, 0.6)
                        Text {
                            id: inUseText
                            anchors.centerIn: parent
                            text: qsTr("In use")
                            color: "white"
                            font { pixelSize: 16; weight: Font.Medium }
                        }
                    }
                }
                // Selection: accent border with a dark outline inside.
                Rectangle {
                    anchors.fill: parent
                    visible: tile.selected
                    color: "transparent"
                    border { color: Theme.accent; width: 4 }
                    Rectangle {
                        anchors { fill: parent; margins: 4 }
                        color: "transparent"
                        border { color: Theme.background; width: 3 }
                    }
                }
            }
        }
    }

    // Atalhos
    Row {
        id: shortcutsRow
        anchors.horizontalCenter: parent.horizontalCenter
        y: 448
        spacing: 18
        Repeater {
            id: shortcutsRepeater
            model: view.shortcuts
            FocusableArea {
                id: shortcut
                required property var modelData
                required property int index
                objectName: "shortcut_" + modelData.id
                width: 60; height: 60
                up: view.lastTile
                onConfirmed: view.openShortcut(modelData.id, modelData.name)

                // Outer selection ring (with a gap in the background color).
                Rectangle {
                    anchors { fill: parent; margins: -6 }
                    radius: width / 2
                    visible: shortcut.selected
                    color: "transparent"
                    border { color: Theme.accent; width: 3 }
                }
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: Theme.lightPanel
                    border { color: shortcut.selected ? Theme.accent : Theme.lightPanel; width: 3 }
                    Icon {
                        anchors.centerIn: parent
                        width: 28; height: 28
                        sourceSize: Qt.size(56, 56)
                        source: "qrc:/lblaunch/icons/" + shortcut.modelData.id + ".svg"
                    }
                }
            }
        }
    }
    Text {
        objectName: "shortcutName"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 522
        height: 24
        text: view.selectedShortcut ? view.current.modelData.name : ""
        color: Theme.accent
        font.pixelSize: 17
    }

    Footer {
        // With a dialog on top (e.g. close the game), the hints follow the tile below.
        readonly property FocusableArea hintsTile: view.selectedTile ? view.current : (!view.isActive ? view.lastTile : null)
        hints: hintsTile && hintsTile.isRunning
               ? [{ btn: "+", caption: qsTr("Options") }, { btn: "X", caption: qsTr("Close software") }, { btn: "A", caption: qsTr("Continue") }]
               : [{ btn: "+", caption: qsTr("Options") }, { btn: "A", caption: qsTr("Start") }]
    }
}
