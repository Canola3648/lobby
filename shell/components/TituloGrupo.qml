// Título de grupo numa lista de configurações (ex.: "Estado da conexão").
import QtQuick
import Lobby.Shell

Item {
    id: grupo
    property string texto: ""
    width: parent ? parent.width : 600
    height: 40
    Rectangle { x: 0; y: 20; width: 3; height: 16; color: Theme.textoDesativado }
    Text {
        x: 11; y: 20; height: 16
        verticalAlignment: Text.AlignVCenter
        text: grupo.texto
        color: Theme.textoSecundario
        font.pixelSize: 13
    }
}
