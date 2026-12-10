// Choice panel that rises from the bottom (mockup: "Who can see..."): a list of
// options with the current one marked. A chooses and closes; B closes without
// changing.
import QtQuick
import Lobby.Shell

Rectangle {
    id: panel
    objectName: "choicePanel"
    anchors.fill: parent
    color: Theme.veil

    property string title: ""
    property string note: ""
    property var options: []
    property int current: 0
    signal choose(int idx)
    signal close()

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = sheet
        Qt.callLater(() => {
            if (FocusEngine.scope !== sheet) return
            const item = repeater.itemAt(Math.max(0, panel.current))
            if (item) FocusEngine.select(item)
        })
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    Connections {
        target: Input
        enabled: !Input.cardOpen
        function onActionFired(action) { if (action === Input.Back) panel.close() }
    }
    // Blocks clicks and mouse hover on the items behind.
    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: panel.close() }

    Rectangle {
        id: sheet
        x: 0; y: 250; width: parent.width; height: parent.height - y
        color: Theme.card
        MouseArea { anchors.fill: parent; hoverEnabled: true }

        Item {
            id: topBar
            x: 28; width: parent.width - 56
            height: Math.max(64, texts.height + 24)
            Column {
                id: texts
                x: 16; y: 14; width: parent.width - 32
                spacing: 4
                Text { text: panel.title; color: Theme.text; font.pixelSize: 20; width: parent.width; elide: Text.ElideRight }
                Text {
                    visible: panel.note !== ""
                    width: parent.width
                    text: panel.note
                    color: Theme.softText
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.divider }
        }

        Flickable {
            id: list
            x: (parent.width - width) / 2; y: topBar.height + 20
            width: 820; height: parent.height - y - 64
            contentHeight: column.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: column
                width: parent.width
                Repeater {
                    id: repeater
                    model: panel.options
                    FocusableArea {
                        id: option
                        required property var modelData
                        required property int index
                        objectName: "option_" + index
                        width: column.width; height: 56
                        onConfirmed: panel.choose(index)
                        onSelectedChanged: if (selected) panel.ensureItemVisible(option)
                        Rectangle {
                            anchors.fill: parent
                            color: option.selected ? Theme.selected : "transparent"
                            border { color: option.selected ? Theme.accent : "transparent"; width: 3 }
                        }
                        Rectangle {
                            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                            height: 1; color: Theme.divider; visible: !option.selected
                        }
                        Text {
                            x: 18; anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 80
                            text: option.modelData
                            color: option.index === panel.current ? Theme.accent : Theme.text
                            font.pixelSize: 19
                            elide: Text.ElideRight
                        }
                        Rectangle {
                            visible: option.index === panel.current
                            anchors { right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter }
                            width: 26; height: 26; radius: 13
                            color: Theme.accent
                            Text { anchors.centerIn: parent; text: "✓"; color: Theme.background; font { pixelSize: 15; weight: Font.Bold } }
                        }
                    }
                }
            }
        }

        Footer { hints: [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }] }
    }

    function ensureItemVisible(item) {
        const y = item.mapToItem(column, 0, 0).y
        if (y < list.contentY) list.contentY = y
        else if (y + item.height > list.contentY + list.height) list.contentY = y + item.height - list.height
    }
}
