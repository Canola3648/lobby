// Mensagem centralizada para seções sem linhas (mockup: "Lista de amigos").
import QtQuick
import Lobby.Shell

Item {
    id: msg
    property string caption: ""
    width: parent ? parent.width : 600
    height: 80 + label.height
    Text {
        id: label
        y: 80
        width: Math.min(640, parent.width)
        anchors.horizontalCenter: parent.horizontalCenter
        text: msg.caption
        color: Theme.softText
        font.pixelSize: 17
        lineHeight: 1.2
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
    }
}
