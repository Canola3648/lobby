// System settings (mockup: split screen). Menu with the 16 sections on the
// left; the rows of the chosen section on the right. In the menu, moving
// already shows the section; Right or A enters the rows; Left or B goes back to
// the menu; B in the menu goes back to Home. The User page uses the same
// screen, with other sections (title, withAvatar, prefix).
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "settingsScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal back()
    signal testInput()

    property string title: qsTr("System Settings")
    // User avatar in the header, instead of the gear icon.
    property bool withAvatar: false
    // File of each section: prefix + Id with the first letter in uppercase +
    // ".qml".
    property string prefix: "sections/Section"
    property var sections: [
        { id: "support", name: qsTr("Support and safety") },
        { id: "airplane", name: qsTr("Airplane mode") },
        { id: "brightness", name: qsTr("Screen brightness") },
        { id: "bluetooth", name: qsTr("Bluetooth audio") },
        { id: "lock", name: qsTr("Screen lock") },
        { id: "parental", name: qsTr("Parental controls") },
        { id: "internet", name: "Internet" },
        { id: "savedData", name: qsTr("Data management") },
        { id: "users", name: qsTr("Users") },
        { id: "avatar", name: "Avatar" },
        { id: "nfc", name: qsTr("NFC figures") },
        { id: "themes", name: qsTr("Themes") },
        { id: "notifications", name: qsTr("Notifications") },
        { id: "sleep", name: qsTr("Sleep mode") },
        { id: "controllers", name: qsTr("Controllers and sensors") },
        { id: "system", name: qsTr("System") }
    ]
    // Divider after these sections (mockup).
    property var dividers: [0, 4, 10, 13]

    property int sectionItem: 0
    // Section to open right away (id), e.g. "users".
    property string initialSection: ""
    readonly property string sectionId: sections[sectionItem].id
    // true when the selection is on the rows on the right.
    property bool inList: false

    // Layers on top: choice panel, dialog and subscreen.
    property var panel: null      // { title, note, options, current, onChooseAction }
    property var dialog: null     // { caption, okText, onConfirmAction }
    // Stacked subscreens (e.g. Internet > Wi-Fi > password). The components
    // live in an array; the ListModel only grows/shrinks at the end, without
    // recreating the pages below.
    property var subscreenComponents: []
    ListModel { id: stack }
    readonly property int subscreenCount: stack.count
    readonly property bool layerOpen: panel !== null || dialog !== null || stack.count > 0

    // --- Actions the sections use
    // ---------------------------------------------
    function choose(title, options, current, onChooseAction, note) {
        panel = { title: title, note: note ?? "", options: options, current: current, onChooseAction: onChooseAction }
    }
    function confirm(caption, okText, onConfirmAction) {
        dialog = { caption: caption, okText: okText, onConfirmAction: onConfirmAction }
    }
    function notify(caption) { dialog = { caption: caption, okText: "", onConfirmAction: null } }
    function openSubscreen(title, comp) {
        // Reassigns (push on a "var" may touch a copy); each subscreen's Loader
        // ignores the same component, so the ones below do not reload.
        subscreenComponents = subscreenComponents.concat([comp])
        stack.append({ title: title })
    }
    function closeSubscreen() {
        if (stack.count === 0) return
        stack.remove(stack.count - 1)
        subscreenComponents = subscreenComponents.slice(0, -1)
    }

    // --- Foco ----------------------------------------------------------------
    function goToMenu() {
        inList = false
        FocusEngine.select(menuRepeater.itemAt(sectionItem).area)
        FocusEngine.scope = menu
    }
    function goToList() {
        if (!hasRows()) return
        inList = true
        FocusEngine.scope = sectionContent
    }
    function hasRows() {
        const search = (item) => {
            for (const child of item.children) {
                if (child instanceof FocusableArea && child.visible && child.isEnabled) return true
                if (search(child)) return true
            }
            return false
        }
        return sectionLoader.item !== null && search(sectionLoader.item)
    }
    function inside(item, ancestor) {
        for (let p = item; p; p = p.parent) if (p === ancestor) return true
        return false
    }

    Component.onCompleted: {
        sectionItem = Math.max(0, sections.findIndex(s => s.id === initialSection))
        FocusEngine.scope = menu
        FocusEngine.select(menuRepeater.itemAt(sectionItem).area)
    }

    Connections {
        target: FocusEngine
        enabled: !view.layerOpen && !Input.cardOpen
        function onCurrentChanged() {
            const a = FocusEngine.current
            if (!a) return
            // The mouse can select on both sides: the mode follows it.
            if (view.inside(a, menu)) {
                if (view.inList || FocusEngine.scope !== menu) { view.inList = false; FocusEngine.scope = menu }
                view.ensureItemVisible(a, menuFlick, menu)
            } else if (view.inside(a, sectionContent)) {
                if (!view.inList || FocusEngine.scope !== sectionContent) { view.inList = true; FocusEngine.scope = sectionContent }
                view.ensureItemVisible(a, listFlick, sectionContent)
            }
        }
        function onHitEdge(direction) {
            if (!view.inList && direction === Input.Right) view.goToList()
            else if (view.inList && direction === Input.Left) view.goToMenu()
        }
    }
    Connections {
        target: Input
        enabled: !view.layerOpen && !Input.cardOpen
        function onActionFired(action) {
            if (action === Input.Back) {
                if (view.inList) view.goToMenu()
                else view.back()
            }
        }
    }

    function ensureItemVisible(item, flick, content) {
        const edgeMargin = 24
        const y = item.mapToItem(content, 0, 0).y
        const high = flick.contentHeight - flick.height
        if (y - edgeMargin < flick.contentY) flick.contentY = Math.max(0, y - edgeMargin)
        else if (y + item.height + edgeMargin > flick.contentY + flick.height)
            flick.contentY = Math.min(Math.max(0, high), y + item.height + edgeMargin - flick.height)
    }

    // --- Header
    // ---------------------------------------------------------------
    Item {
        x: 28; width: parent.width - 56; height: 72
        Icon {
            id: icon
            visible: !view.withAvatar
            x: 16; anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 30
            sourceSize: Qt.size(60, 60)
            source: "qrc:/lblaunch/icons/settings.svg"
        }
        Avatar {
            visible: view.withAvatar
            x: 13; anchors.verticalCenter: parent.verticalCenter
            size: 36
        }
        Text {
            objectName: "screenTitle"
            anchors { left: icon.right; leftMargin: view.withAvatar ? 20 : 14; verticalCenter: parent.verticalCenter }
            text: view.title
            color: Theme.text
            font { pixelSize: 22; weight: Font.Medium }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
    }

    // --- Menu ----------------------------------------------------------------
    Rectangle {
        x: 0; y: 72; width: 290; height: parent.height - 72 - 64
        color: Theme.sideMenu
        Flickable {
            id: menuFlick
            anchors.fill: parent
            contentHeight: menu.height + 32
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Behavior on contentY { NumberAnimation { duration: 120 } }
            Column {
                id: menu
                objectName: "settingsMenu"
                x: 36; y: 16
                width: 230
                Repeater {
                    id: menuRepeater
                    model: view.sections
                    Column {
                        id: input
                        required property var modelData
                        required property int index
                        readonly property FocusableArea area: itemMenu
                        width: 230
                        FocusableArea {
                            id: itemMenu
                            objectName: "section_" + input.modelData.id
                            width: 230; height: 44
                            onSelectedChanged: if (selected) view.sectionItem = input.index
                            onConfirmed: { view.sectionItem = input.index; view.goToList() }
                            readonly property bool current: view.sectionItem === input.index
                            Rectangle {
                                anchors.fill: parent
                                color: itemMenu.current ? Theme.selected : "transparent"
                                border { color: itemMenu.selected || (itemMenu.current && view.inList) ? Theme.accent : "transparent"; width: 3 }
                                opacity: itemMenu.selected || itemMenu.current ? 1 : 0
                            }
                            Text {
                                x: 12; anchors.verticalCenter: parent.verticalCenter
                                width: parent.width - 24
                                text: input.modelData.name
                                color: itemMenu.current ? Theme.accent : Theme.text
                                font.pixelSize: 16
                                elide: Text.ElideRight
                            }
                        }
                        Item {
                            width: 230; height: 2
                        }
                        Item {
                            visible: view.dividers.indexOf(input.index) >= 0
                            width: 230; height: 23
                            Rectangle { x: 6; y: 10; width: 224; height: 1; color: Theme.divider }
                        }
                    }
                }
            }
        }
    }

    // --- Section content
    // ------------------------------------------------------
    Flickable {
        id: listFlick
        x: 290 + 40; y: 72; width: parent.width - x - 56; height: parent.height - 72 - 64
        contentHeight: sectionContent.height + 44
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Behavior on contentY { NumberAnimation { duration: 120 } }
        Item {
            id: sectionContent
            objectName: "sectionContent"
            y: 20
            width: listFlick.width
            height: sectionLoader.item ? sectionLoader.item.height : 0
            Loader {
                id: sectionLoader
                width: parent.width
                source: view.prefix + view.sectionId.charAt(0).toUpperCase() + view.sectionId.slice(1) + ".qml"
                onLoaded: { item.width = Qt.binding(() => sectionContent.width); item.view = view; listFlick.contentY = 0 }
            }
        }
    }

    Footer {
        visible: stack.count === 0
        hints: [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
    }

    // --- Camadas -------------------------------------------------------------
    Repeater {
        model: stack
        Subscreen {
            required property var model
            required property int index
            title: model.title
            z: 5
            level: index
            comp: view.subscreenComponents[index] ?? null
            settings: view
            onClose: view.closeSubscreen()
        }
    }
    Loader {
        anchors.fill: parent
        active: view.panel !== null
        z: 6
        sourceComponent: ChoicePanel {
            title: view.panel.title
            note: view.panel.note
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
            okText: view.dialog.okText
            onOk: { const f = view.dialog.onConfirmAction; view.dialog = null; if (f) f() }
            onCancel: view.dialog = null
        }
    }
}
