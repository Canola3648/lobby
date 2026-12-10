// Navigable text field. With a controller connected, A opens the virtual
// keyboard; without a controller, typing goes straight to the physical keyboard
// (Enter/Esc leave).
import QtQuick
import Lobby.Shell

FocusableArea {
    id: field
    property string label: ""
    property string caption: ""
    property bool password: false
    property int max: 32
    property string placeholder: ""
    // Sentence at the top of the virtual keyboard.
    property string question: password ? qsTr("Enter the password.") : qsTr("Enter the text.")
    property int fontSize: 18
    readonly property bool editing: input.activeFocus

    signal edited()

    implicitWidth: 300
    implicitHeight: (label ? captionLabel.height + 6 : 0) + box.height

    function apply(newOne) { caption = newOne; edited() }

    onConfirmed: {
        if (Input.controllerConnected) Keyboard.open(field)
        else input.forceActiveFocus()
    }

    Text {
        id: captionLabel
        visible: field.label !== ""
        text: field.label
        color: Theme.secondaryText
        font.pixelSize: 13
    }
    Rectangle {
        id: box
        y: field.label ? captionLabel.height + 6 : 0
        width: parent.width
        height: field.fontSize + 30
        color: Theme.panel
        border { color: field.selected || field.editing ? Theme.accent : Theme.disabledText; width: field.selected ? 3 : 2 }

        TextInput {
            id: input
            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
            verticalAlignment: TextInput.AlignVCenter
            text: field.caption
            color: Theme.text
            font.pixelSize: field.fontSize
            echoMode: field.password ? TextInput.Password : TextInput.Normal
            passwordCharacter: "•"
            maximumLength: field.max
            clip: true
            activeFocusOnPress: false
            onTextEdited: { field.caption = text; field.edited() }
            Keys.onPressed: (e) => {
                if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter || e.key === Qt.Key_Escape || e.key === Qt.Key_Tab) {
                    input.focus = false
                    e.accepted = true
                    if (e.key === Qt.Key_Tab) FocusEngine.moveFocus(Input.Down)
                } else if (e.key === Qt.Key_Up || e.key === Qt.Key_Down) {
                    input.focus = false
                    FocusEngine.moveFocus(e.key === Qt.Key_Up ? Input.Up : Input.Down)
                    e.accepted = true
                }
            }
        }
        Text {
            anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter }
            visible: field.caption === "" && !field.editing
            text: field.placeholder
            color: Theme.disabledText
            font.pixelSize: field.fontSize
        }
    }
    // Leave the field when the selection moves to another item.
    onSelectedChanged: if (!selected) input.focus = false
}
