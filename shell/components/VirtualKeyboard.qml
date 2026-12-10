// Virtual keyboard (mockup Keyboard.dc.html): text strip at the top and the
// keys below. B deletes, Y space, + OK, X cancels, L/R move the cursor, LS
// toggles uppercase. The physical keyboard also types here.
import QtQuick
import Lobby.Shell

Item {
    id: keyboard
    objectName: "virtualKeyboard"
    anchors.fill: parent

    property var field: Keyboard.field
    // Copy of the field text: only goes back to it on OK.
    property string caption: ""
    property int cursor: 0
    property bool shift: false
    property string layout: "abc"
    property string notice: ""
    readonly property int max: field ? field.max : 32
    readonly property bool password: field ? field.password : false

    readonly property string row1: "1234567890="
    readonly property string row4: "zxcvbnm,.-+"
    readonly property var layouts: ({
        abc: [row1, "qwertyuiop°", "asdfghjklçª", row4],
        sym: [row1, "@#$%&*()_/\\", "\"';:!?[]{}|", "~^`<>€£¥§•…"],
        acc: [row1, "àáâãäåèéêëì", "íîïòóôõöùúû", row4],
        ext: [row1, "ñńņňçćčšśžź", "ýÿłđßæœøþðü", row4]
    })

    property QtObject previousScope: null
    property FocusableArea previousSelection: null

    Component.onCompleted: {
        caption = field ? field.caption : ""
        cursor = caption.length
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = panel
        Qt.callLater(() => FocusEngine.select(initialKey))
        captureKeys.forceActiveFocus()
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }

    function insertChar(ch) {
        if (caption.length >= max) { notice = qsTr("Limit of ") + max + qsTr(" characters."); return }
        caption = caption.slice(0, cursor) + ch + caption.slice(cursor)
        cursor += ch.length
        shift = false
        notice = ""
    }
    function deleteItem() {
        if (cursor === 0) return
        caption = caption.slice(0, cursor - 1) + caption.slice(cursor)
        cursor -= 1
        notice = ""
    }
    function confirm() {
        if (field) field.apply(caption)
        Keyboard.close()
    }
    function cancel() { Keyboard.close() }

    Connections {
        target: Input
        function onActionFired(action) {
            switch (action) {
            case Input.Back: keyboard.deleteItem(); break
            case Input.ActionY: keyboard.insertChar(" "); break
            case Input.Plus: keyboard.confirm(); break
            case Input.ActionX: keyboard.cancel(); break
            case Input.L: keyboard.cursor = Math.max(0, keyboard.cursor - 1); break
            case Input.R: keyboard.cursor = Math.min(keyboard.caption.length, keyboard.cursor + 1); break
            case Input.LeftStick: keyboard.shift = !keyboard.shift; break
            }
        }
    }

    // Physical keyboard typing straight into the virtual keyboard.
    Item {
        id: captureKeys
        focus: true
        Keys.onPressed: (e) => {
            if (e.key === Qt.Key_Backspace) { keyboard.deleteItem(); e.accepted = true }
            else if (e.text.length === 1 && e.text >= " ") { keyboard.insertChar(e.text); e.accepted = true }
        }
    }

    // Top strip: prompt and text
    Rectangle {
        width: parent.width; height: 300
        color: Qt.rgba(24 / 255, 24 / 255, 28 / 255, 0.92)
        Row {
            x: 64; y: 34
            spacing: 14
            Avatar { size: 34; admin: false; anchors.verticalCenter: parent.verticalCenter }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: keyboard.field ? keyboard.field.question : ""
                color: Theme.text
                font.pixelSize: 20
            }
        }
        Item {
            x: 380; y: 130; width: 520
            Row {
                id: textRow
                objectName: "keyboardText"
                property string value: keyboard.caption
                height: 62
                x: 4
                Text {
                    anchors.bottom: parent.bottom
                    text: (keyboard.password ? "•".repeat(keyboard.caption.length) : keyboard.caption).slice(0, keyboard.cursor)
                    color: Theme.text
                    font { pixelSize: 44; weight: Font.Medium }
                }
                Rectangle { anchors.bottom: parent.bottom; anchors.bottomMargin: 6; width: 3; height: 46; color: Theme.accent }
                Text {
                    anchors.bottom: parent.bottom
                    text: (keyboard.password ? "•".repeat(keyboard.caption.length) : keyboard.caption).slice(keyboard.cursor)
                    color: Theme.text
                    font { pixelSize: 44; weight: Font.Medium }
                }
            }
            Rectangle { y: 68; width: parent.width; height: 3; color: Theme.text }
            Text {
                y: 79; width: parent.width
                horizontalAlignment: Text.AlignRight
                text: keyboard.caption.length + "/" + keyboard.max
                color: "#C9C9D0"
                font.pixelSize: 17
            }
            Text {
                y: 104
                text: keyboard.notice
                color: Theme.accent
                font.pixelSize: 15
            }
        }
    }

    // Teclas
    Rectangle {
        id: panel
        y: 300; width: parent.width; height: parent.height - 300
        color: Qt.rgba(94 / 255, 94 / 255, 100 / 255, 0.97)
        TapHandler {} // does not let the click through

        component Key: FocusableArea {
            id: key
            property int column: 1
            property int row: 1
            property int colSpan: 1
            property int rowSpan: 1
            property string label: ""
            property color background: "#6A6A70"
            property color labelColor: "white"
            property int labelSize: 20
            property string shortcut: "" // glyph in the corner (B, Y, +)
            property bool underlined: false
            x: 114 + (column - 1) * 84
            y: 14 + (row - 1) * 68
            width: column + colSpan - 1 === 12 ? 128 : colSpan * 80 + (colSpan - 1) * 4
            height: rowSpan * 64 + (rowSpan - 1) * 4
            Rectangle {
                anchors.fill: parent
                color: key.background
                border { color: key.selected ? Theme.accent : "transparent"; width: 4 }
            }
            Text {
                anchors.centerIn: parent
                text: key.label
                color: key.labelColor
                font.pixelSize: key.labelSize
            }
            Rectangle {
                visible: key.underlined
                anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 14 }
                width: 44; height: 3; color: Theme.accent
            }
            Glyph {
                visible: key.shortcut !== ""
                btn: key.shortcut
                size: 20
                color: Theme.background
                textColor: Theme.text
                anchors { right: parent.right; top: parent.top; margins: 6 }
            }
        }

        Repeater {
            model: 4
            Repeater {
                id: keysRow
                required property int index
                readonly property int lineNumber: index
                model: keyboard.layouts[keyboard.layout][lineNumber].length
                Key {
                    id: characterKey
                    required property int index
                    readonly property string character: keyboard.layouts[keyboard.layout][keysRow.lineNumber][index]
                    objectName: "key_" + keysRow.lineNumber + "_" + index
                    column: index + 1
                    row: keysRow.lineNumber + 1
                    label: keyboard.shift ? character.toUpperCase() : character
                    background: "#77777D"
                    labelSize: 30
                    onConfirmed: keyboard.insertChar(label)
                    Component.onCompleted: if (keysRow.lineNumber === 2 && index === 0) keyboard.initialKey = characterKey
                }
            }
        }
        Key { column: 1; row: 5; label: "PT"; onConfirmed: keyboard.notice = qsTr("Keyboard language: Portuguese (Brazil)") }
        Key {
            column: 2; row: 5; label: "⇧"; labelSize: 28
            labelColor: keyboard.shift ? Theme.accent : "white"
            onConfirmed: keyboard.shift = !keyboard.shift
        }
        Repeater {
            model: [["abc", "ABC"], ["sym", "#+="], ["acc", "ÀÁÂ"], ["ext", "ÑŃŅ"]]
            Key {
                required property var modelData
                required property int index
                column: 3 + index; row: 5
                label: modelData[1]; labelSize: 19
                labelColor: keyboard.layout === modelData[0] ? Theme.accent : "white"
                underlined: keyboard.layout === modelData[0]
                onConfirmed: keyboard.layout = modelData[0]
            }
        }
        Key {
            objectName: "spaceKey"
            column: 7; row: 5; colSpan: 5
            label: qsTr("Space"); background: "#8A8A90"; labelSize: 21; shortcut: "Y"
            onConfirmed: keyboard.insertChar(" ")
        }
        Key {
            objectName: "deleteKey"
            column: 12; row: 1
            label: "⌫"; background: Theme.text; labelColor: "#3A3A40"; labelSize: 30; shortcut: "B"
            onConfirmed: keyboard.deleteItem()
        }
        Key {
            column: 12; row: 2; rowSpan: 2
            label: "Enter"; labelColor: "#9A9AA0"
            onConfirmed: keyboard.notice = qsTr("This field has a single line.")
        }
        Key {
            objectName: "okKey"
            column: 12; row: 4; rowSpan: 2
            label: "OK"; background: Theme.accent; labelColor: "#1E1E22"; labelSize: 24; shortcut: "+"
            onConfirmed: keyboard.confirm()
        }

        // Keyboard footer
        Item {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 40; rightMargin: 40 }
            height: 58
            Row {
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                spacing: 26
                component Hint: Row {
                    property string btn
                    property string caption
                    property var action: null
                    spacing: 8
                    Glyph { btn: parent.btn; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: parent.caption; color: Theme.text; font.pixelSize: 18; anchors.verticalCenter: parent.verticalCenter }
                    TapHandler { onTapped: if (parent.action) parent.action() }
                }
                Hint { btn: "L"; caption: "←"; action: () => keyboard.cursor = Math.max(0, keyboard.cursor - 1) }
                Hint { btn: "R"; caption: "→"; action: () => keyboard.cursor = Math.min(keyboard.caption.length, keyboard.cursor + 1) }
                Hint { btn: "LS"; caption: qsTr("Shift"); action: () => keyboard.shift = !keyboard.shift }
                Hint { btn: "X"; caption: qsTr("Cancel"); action: () => keyboard.cancel() }
                Hint { btn: "A"; caption: qsTr("Select") }
            }
        }
    }

    property FocusableArea initialKey: null
}
