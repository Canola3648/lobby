// Virtual keyboard service: a field asks to be edited and Main shows the
// VirtualKeyboard on top of everything while "field" is not null.
pragma Singleton
import QtQuick

QtObject {
    // InputField being edited (or null).
    property var field: null
    readonly property bool isOpen: field !== null

    function open(c) { field = c }
    function close() { field = null }
}
