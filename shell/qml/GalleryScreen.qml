// Gallery (mockup): screenshots and videos from the Pictures and Videos
// folders, in a grid of 4 per row (16:9), newest first. A opens the full-screen
// viewer; Y filters; X enters multiple selection to delete several at once.
// Deleting sends to the trash.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "galleryScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal back()

    // Filter: "" = everything, "screenshots", "videos" or the source (game id).
    property string filter: ""
    readonly property var items: Gallery.items.filter(i =>
        filter === "" || (filter === "captures" && !i.video) || (filter === "videos" && i.video) || i.origin === filter)
    // Viewer open (index in "items") or -1.
    property int viewing: -1
    property bool selecting: false
    property var markedItems: []          // caminhos
    property string currentSelection: ""   // path of the selected item, to go back to it
    property var panel: null          // { title, options, current, onChooseAction }
    property var dialog: null         // { caption, subtitle, okText, onConfirmAction }
    readonly property bool layerOpen: panel !== null || dialog !== null

    function mark(path) {
        const i = markedItems.indexOf(path)
        markedItems = i >= 0 ? markedItems.filter(c => c !== path) : markedItems.concat([path])
    }
    function selectItem(idx) {
        const item = grid.itemAt(Math.max(0, Math.min(idx, items.length - 1)))
        if (item) FocusEngine.select(item)
    }
    function indexOfPath(path) { return items.findIndex(i => i.path === path) }

    Component.onCompleted: {
        FocusEngine.scope = grid.count > 0 ? content : view
        selectItem(0)
    }
    // The list changed (new screenshot, filter, deletion): keeps the selection where
    // possible. In the viewer, stays on the same file (a new screenshot comes in at the start
    // of the list).
    property string viewingPath: ""
    onViewingChanged: viewingPath = viewing >= 0 && viewing < items.length ? items[viewing].path : ""
    onItemsChanged: {
        // Right away, without waiting: otherwise the viewer shows another item
        // for an instant and the video player restarts.
        if (viewing >= 0) {
            const v = indexOfPath(viewingPath)
            viewing = v >= 0 ? v : Math.min(viewing, items.length - 1)
        }
        Qt.callLater(refreshSelection)
    }
    function refreshSelection() {
        const i = indexOfPath(currentSelection)
        selectItem(i >= 0 ? i : 0)
    }

    Connections {
        target: Input
        enabled: !view.layerOpen && !Input.cardOpen
        function onActionFired(action) {
            if (view.viewing >= 0) {
                const video = player.working ? player.item : null
                if (action === Input.Back) { const i = view.viewing; view.viewing = -1; view.selectItem(i) }
                else if (video && action === Input.Confirm) video.toggle()
                else if (video && action === Input.Left) video.skip(-5000)
                else if (video && action === Input.Right) video.skip(5000)
                else if (action === Input.Left || action === Input.L) view.viewing = (view.viewing - 1 + view.items.length) % view.items.length
                else if (action === Input.Right || action === Input.R) view.viewing = (view.viewing + 1) % view.items.length
                else if (action === Input.ActionY) view.showDetails(view.items[view.viewing])
                else if (action === Input.ActionX) view.confirmDelete([view.items[view.viewing].path])
                return
            }
            if (action === Input.Back) {
                if (view.selecting) { view.selecting = false; view.markedItems = [] }
                else view.back()
            } else if (action === Input.ActionY && !view.selecting) {
                view.chooseFilter()
            } else if (action === Input.ActionX && view.items.length > 0) {
                if (!view.selecting) { view.selecting = true; view.markedItems = [] }
                else if (view.markedItems.length > 0) view.confirmDelete(view.markedItems)
            }
        }
    }
    // The viewer covers everything: the arrows change the picture, not the grid
    // item.
    Binding { target: FocusEngine; property: "scope"; value: view; when: view.viewing >= 0 && !view.layerOpen }

    function chooseFilter() {
        const origins = []
        for (const i of Gallery.items) if (!origins.some(o => o.id === i.origin)) origins.push({ id: i.origin, name: i.name })
        const ids = ["", "captures", "videos"].concat(origins.map(o => o.id))
        const names = [qsTr("All"), qsTr("Screenshots only"), qsTr("Videos only")].concat(origins.map(o => o.name))
        panel = { title: qsTr("Filter"), options: names, current: Math.max(0, ids.indexOf(filter)),
                   onChooseAction: (i) => { filter = ids[i]; currentSelection = "" } }
    }
    function showDetails(item) {
        const d = Gallery.details(item.path)
        dialog = { caption: item.name + " · " + item.date,
                    subtitle: (d.resolution ? d.resolution + " · " : "") + d.size + "\n" + d.folder + "/" + d.file,
                    okText: "", onConfirmAction: null }
    }
    function confirmDelete(paths) {
        const n = paths.length
        const video = n === 1 && Gallery.isVideo(paths[0])
        dialog = { caption: video ? qsTr("Delete this video?") : n === 1 ? qsTr("Delete this screenshot?") : qsTr("Delete ") + n + qsTr(" captures?"),
                    subtitle: qsTr("The files go to the trash."), okText: qsTr("Delete"),
                    onConfirmAction: () => {
                        Gallery.deleteItem(paths)
                        selecting = false
                        markedItems = []
                        if (viewing >= 0 && items.length === 0) viewing = -1
                    } }
    }

    // --- Header
    // ---------------------------------------------------------------------
    Item {
        x: 28; width: parent.width - 56; height: 72
        Icon {
            id: icon
            x: 16; anchors.verticalCenter: parent.verticalCenter
            width: 28; height: 28
            sourceSize: Qt.size(56, 56)
            source: "qrc:/lblaunch/icons/gallery.svg"
        }
        Text {
            anchors { left: icon.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
            text: qsTr("Gallery")
            color: Theme.text
            font { pixelSize: 22; weight: Font.Medium }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
    }
    Item {
        x: 80; y: 72; width: parent.width - 160; height: 44
        Text {
            objectName: "galleryCount"
            anchors.verticalCenter: parent.verticalCenter
            text: view.selecting ? qsTr("Choose the captures (") + view.markedItems.length + qsTr(" marked") + (view.markedItems.length === 1 ? "" : "s") + ")"
                  : (view.filter === "" ? qsTr("All screenshots and videos") : view.filter === "captures" ? qsTr("Screenshots")
                     : view.filter === "videos" ? qsTr("Videos") : (view.items[0]?.name ?? "")) + " (" + view.items.length + ")"
            color: Theme.softText
            font.pixelSize: 15
        }
        Text {
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            text: qsTr("Pictures and Videos on this device")
            color: Theme.secondaryText
            font.pixelSize: 15
        }
    }

    // --- Grade ---------------------------------------------------------------
    Flickable {
        id: flick
        x: 80; y: 120; width: parent.width - 160; height: parent.height - y - 64
        contentHeight: content.height + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Behavior on contentY { NumberAnimation { duration: 120 } }
        Grid {
            id: content
            y: 4
            columns: 4
            spacing: 14
            readonly property real side: (flick.width - 3 * spacing) / 4
            Repeater {
                id: grid
                model: view.items
                FocusableArea {
                    id: item
                    required property var modelData
                    required property int index
                    objectName: "photo" + index
                    width: content.side; height: Math.round(content.side * 9 / 16)
                    readonly property bool marked: view.markedItems.indexOf(modelData.path) >= 0
                    onSelectedChanged: if (selected) {
                        view.currentSelection = modelData.path
                        const y = item.y + content.y
                        if (y < flick.contentY) flick.contentY = Math.max(0, y - 8)
                        else if (y + height > flick.contentY + flick.height) flick.contentY = y + height - flick.height + 8
                    }
                    onConfirmed: {
                        if (view.selecting) view.mark(modelData.path)
                        else view.viewing = index
                    }
                    Rectangle { anchors.fill: parent; color: Theme.lightPanel }
                    Image {
                        anchors.fill: parent
                        visible: source != ""
                        source: item.modelData.video ? item.modelData.thumbnail : item.modelData.url
                        sourceSize: Qt.size(320, 180)
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        cache: false
                    }
                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop { position: 0; color: Qt.rgba(0, 0, 0, 0.45) }
                            GradientStop { position: 0.35; color: "transparent" }
                        }
                    }
                    Text {
                        x: 10; y: 8
                        width: parent.width - 20
                        text: item.modelData.name
                        color: "white"
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        visible: item.modelData.video
                        anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
                        width: 30; height: 22
                        color: Qt.rgba(0, 0, 0, 0.6)
                        Text { anchors.centerIn: parent; text: "▶"; color: "white"; font.pixelSize: 12 }
                    }
                    // Multiple selection: round marker in the corner.
                    Rectangle {
                        visible: view.selecting
                        anchors { right: parent.right; top: parent.top; margins: 8 }
                        width: 26; height: 26; radius: 13
                        color: item.marked ? Theme.accent : Qt.rgba(0, 0, 0, 0.5)
                        border { color: "white"; width: 2 }
                        Text { anchors.centerIn: parent; visible: item.marked; text: "✓"; color: "white"; font { pixelSize: 15; weight: Font.Bold } }
                    }
                    Rectangle {
                        anchors.fill: parent
                        visible: item.selected
                        color: "transparent"
                        border { color: Theme.accent; width: 4 }
                        Rectangle { anchors { fill: parent; margins: 4 } color: "transparent"; border { color: Theme.background; width: 2 } }
                    }
                }
            }
        }
    }
    Text {
        anchors.centerIn: parent
        visible: view.items.length === 0
        horizontalAlignment: Text.AlignHCenter
        text: Gallery.items.length === 0
              ? qsTr("No captures yet.\nUse the capture button on the controller, View + LB or Print Screen.")
              : qsTr("Nothing matches this filter.")
        color: Theme.secondaryText
        font.pixelSize: 18
        lineHeight: 1.3
    }

    Footer {
        visible: view.viewing < 0
        hints: view.selecting
               ? [{ btn: "X", caption: qsTr("Delete") }, { btn: "B", caption: qsTr("Cancel") }, { btn: "A", caption: qsTr("Mark") }]
               : view.items.length > 0
                 ? [{ btn: "Y", caption: qsTr("Filter") }, { btn: "X", caption: qsTr("Multiple selection") }, { btn: "B", caption: qsTr("Back") }, { btn: "A", caption: qsTr("Open") }]
                 : [{ btn: "Y", caption: qsTr("Filter") }, { btn: "B", caption: qsTr("Back") }]
    }

    // --- Visualizador --------------------------------------------------------
    Rectangle {
        id: viewer
        objectName: "viewer"
        anchors.fill: parent
        visible: view.viewing >= 0
        color: "black"
        // By path, not by index: the list can change with the viewer open.
        readonly property var item: view.viewing >= 0 ? (view.items.find(i => i.path === view.viewingPath) ?? null) : null
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) { const i = view.viewing; view.viewing = -1; view.selectItem(i) } } }
        Image {
            anchors.fill: parent
            visible: viewer.item && !viewer.item.video
            source: viewer.item && !viewer.item.video ? viewer.item.url : ""
            sourceSize: Qt.size(1920, 1080)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: false
        }
        // Video: player in a separate file (see PlayerVideo.qml).
        Loader {
            id: player
            objectName: "playerLoader"
            anchors.fill: parent
            active: viewer.visible && (viewer.item?.video ?? false)
            source: "PlayerVideo.qml"
            onLoaded: { item.isActive = Qt.binding(() => view.visible); item.source = Qt.binding(() => viewer.item?.url ?? ""); item.cover = Qt.binding(() => viewer.item?.thumbnail ?? "") }
            readonly property bool working: status === Loader.Ready
        }
        Text {
            anchors.centerIn: parent
            visible: player.active && player.status === Loader.Error
            text: qsTr("Videos can't be played: the Qt multimedia module is missing.")
            color: "#D7D7DD"
            font.pixelSize: 20
        }
        Rectangle {
            width: parent.width; height: 64
            color: Qt.rgba(0, 0, 0, 0.75)
            Text { x: 32; anchors.verticalCenter: parent.verticalCenter; text: viewer.item?.name ?? ""; color: "white"; font.pixelSize: 18 }
            Text { anchors.right: parent.right; anchors.rightMargin: 32; anchors.verticalCenter: parent.verticalCenter; text: viewer.item?.date ?? ""; color: "#D7D7DD"; font.pixelSize: 15 }
        }
        Repeater {
            model: [-1, 1]
            Rectangle {
                required property int modelData
                visible: view.items.length > 1
                x: modelData < 0 ? 20 : parent.width - width - 20
                y: 316; width: 48; height: 88
                color: Qt.rgba(0, 0, 0, 0.5)
                Text { anchors.centerIn: parent; text: modelData < 0 ? "‹" : "›"; color: "white"; font.pixelSize: 44 }
                MouseArea {
                    anchors.fill: parent
                    onClicked: view.viewing = (view.viewing + modelData + view.items.length) % view.items.length
                }
            }
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width; height: 64
            color: Qt.rgba(0, 0, 0, 0.75)
            Text {
                objectName: "viewerPosition"
                x: 32; anchors.verticalCenter: parent.verticalCenter
                text: (view.viewing + 1) + " / " + view.items.length
                color: "#D7D7DD"
                font.pixelSize: 15
            }
            Row {
                anchors { right: parent.right; rightMargin: 32; verticalCenter: parent.verticalCenter }
                spacing: 24
                Repeater {
                    model: (player.working ? [{ btn: "A", caption: player.item?.playing ? qsTr("Pause") : qsTr("Play") }] : [])
                           .concat([{ btn: "Y", caption: qsTr("Details") }, { btn: "X", caption: qsTr("Delete") }, { btn: "B", caption: qsTr("Back") }])
                    Row {
                        required property var modelData
                        spacing: 8
                        Glyph { anchors.verticalCenter: parent.verticalCenter; btn: modelData.btn; textColor: "black" }
                        Text { anchors.verticalCenter: parent.verticalCenter; text: modelData.caption; color: "white"; font.pixelSize: 16 }
                    }
                }
            }
        }
    }

    // --- Camadas -------------------------------------------------------------
    Loader {
        anchors.fill: parent
        active: view.panel !== null
        z: 6
        sourceComponent: ChoicePanel {
            title: view.panel.title
            options: view.panel.options
            current: view.panel.current
            onChoose: (i) => { const f = view.panel.onChooseAction; view.panel = null; f(i) }
            onClose: view.panel = null
        }
    }
    Loader {
        anchors.fill: parent
        active: view.dialog !== null
        z: 7
        sourceComponent: ConfirmationDialog {
            caption: view.dialog.caption
            subtitle: view.dialog.subtitle ?? ""
            okText: view.dialog.okText
            onOk: { const f = view.dialog.onConfirmAction; view.dialog = null; if (f) f() }
            onCancel: view.dialog = null
        }
    }
}
