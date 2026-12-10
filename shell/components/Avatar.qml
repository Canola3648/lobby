// Ícone de usuário: cor de fundo + desenho (ou a inicial do apelido).
// Administrador: anel dourado por dentro da borda.
import QtQuick
import Lobby.Shell

Rectangle {
    id: avatar
    property int size: 48
    property color colorValue: User.iconColor
    property string drawing: User.iconDrawing
    property string nickname: User.nickname
    property bool admin: User.admin
    property bool round: true

    readonly property int ring: Math.max(2, Math.round(size * 0.06))

    width: size; height: size
    radius: round ? size / 2 : 0
    color: colorValue

    Text {
        visible: avatar.drawing === "letter"
        anchors.centerIn: parent
        text: avatar.nickname.slice(0, 1).toUpperCase()
        color: "white"
        font { pixelSize: Math.round(avatar.size * 0.45); weight: Font.Bold }
    }
    Image {
        visible: avatar.drawing !== "letter"
        anchors.centerIn: parent
        width: Math.round(avatar.size * 0.58); height: width
        sourceSize: Qt.size(width * 2, height * 2)
        source: visible ? "qrc:/lblaunch/avatar/" + avatar.drawing + ".svg" : ""
    }
    // Anel de administrador (dourado, com uma sombra fina por dentro).
    Rectangle {
        visible: avatar.admin
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border { color: Theme.admin; width: avatar.ring }
        Rectangle {
            anchors { fill: parent; margins: avatar.ring }
            radius: Math.max(0, parent.radius - avatar.ring)
            color: "transparent"
            border { color: Qt.rgba(0, 0, 0, 0.35); width: 2 }
        }
    }
}
