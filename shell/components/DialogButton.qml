// Botão de diálogo (ex.: Agora não / Tornar administrador, Começar).
import QtQuick
import Lobby.Shell

FocusableArea {
    id: btn
    property string caption: ""
    property bool primary: false
    height: 52
    opacity: isEnabled ? 1 : 0.5

    Rectangle {
        anchors.fill: parent
        color: btn.primary || btn.selected ? Theme.panel : "transparent"
        border {
            color: btn.selected ? Theme.accent : (btn.primary ? Theme.accent : Theme.disabledText)
            width: btn.selected ? 3 : 2
        }
    }
    Text {
        anchors.centerIn: parent
        text: btn.caption
        color: btn.primary ? Theme.accent : Theme.text
        font.pixelSize: 17
    }
}
