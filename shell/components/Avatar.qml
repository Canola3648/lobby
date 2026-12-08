// Ícone de usuário: cor de fundo + desenho (ou a inicial do apelido).
// Administrador: anel dourado por dentro da borda.
import QtQuick
import Lobby.Shell

Rectangle {
    id: avatar
    property int tamanho: 48
    property color cor: Usuario.corIcone
    property string desenho: Usuario.desenhoIcone
    property string apelido: Usuario.apelido
    property bool administrador: Usuario.administrador
    property bool redondo: true

    readonly property int anel: Math.max(2, Math.round(tamanho * 0.06))

    width: tamanho; height: tamanho
    radius: redondo ? tamanho / 2 : 0
    color: cor

    Text {
        visible: avatar.desenho === "letra"
        anchors.centerIn: parent
        text: avatar.apelido.slice(0, 1).toUpperCase()
        color: "white"
        font { pixelSize: Math.round(avatar.tamanho * 0.45); weight: Font.Bold }
    }
    Image {
        visible: avatar.desenho !== "letra"
        anchors.centerIn: parent
        width: Math.round(avatar.tamanho * 0.58); height: width
        sourceSize: Qt.size(width * 2, height * 2)
        source: visible ? "qrc:/lblaunch/avatar/" + avatar.desenho + ".svg" : ""
    }
    // Anel de administrador (dourado, com uma sombra fina por dentro).
    Rectangle {
        visible: avatar.administrador
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border { color: Theme.administrador; width: avatar.anel }
        Rectangle {
            anchors { fill: parent; margins: avatar.anel }
            radius: Math.max(0, parent.radius - avatar.anel)
            color: "transparent"
            border { color: Qt.rgba(0, 0, 0, 0.35); width: 2 }
        }
    }
}
