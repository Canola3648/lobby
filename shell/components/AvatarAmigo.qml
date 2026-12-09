// Círculo de um amigo do Serviço online: inicial do nome numa cor tirada do
// ID, com o ponto verde quando está online. (O avatar de verdade chega com a
// mensagem de perfil, na Fase 4.)
import QtQuick
import Lobby.Shell

Item {
    id: av
    property string nome: ""
    property string idAmigo: ""
    property bool online: false
    property int tamanho: 56
    width: tamanho; height: tamanho
    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: Social.corDoAmigo(av.idAmigo)
        Text {
            anchors.centerIn: parent
            text: av.nome.length > 0 ? av.nome[0].toUpperCase() : "?"
            color: "white"
            font { pixelSize: av.tamanho * 0.45; weight: Font.Bold }
        }
    }
    Rectangle {
        visible: av.online
        anchors { right: parent.right; bottom: parent.bottom }
        width: av.tamanho * 0.3; height: width; radius: width / 2
        color: Theme.destaque
        border { color: Theme.fundo; width: 2 }
    }
}
