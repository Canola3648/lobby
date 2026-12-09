// Linha de um amigo (Lista de amigos, Conversas e pedidos): círculo, nome,
// estado e contador de mensagens não lidas.
import QtQuick
import Lobby.Shell

AreaFocavel {
    id: linha
    property var amigo: ({})
    property string detalhe: amigo.online ? "Online" : "Offline"
    width: parent ? parent.width : 600
    height: 84
    Rectangle {
        anchors.fill: parent
        color: linha.selecionado ? Theme.selecionado : "transparent"
        border { color: linha.selecionado ? Theme.destaque : "transparent"; width: 3 }
    }
    AvatarAmigo {
        id: circulo
        x: 18; anchors.verticalCenter: parent.verticalCenter
        nome: linha.amigo.nome ?? ""
        idAmigo: linha.amigo.id ?? ""
        online: linha.amigo.online ?? false
    }
    Column {
        anchors { left: circulo.right; leftMargin: 18; right: contador.left; rightMargin: 12; verticalCenter: parent.verticalCenter }
        spacing: 4
        Text {
            width: parent.width
            text: linha.amigo.nome ?? ""
            color: Theme.texto
            font.pixelSize: 19
            elide: Text.ElideRight
        }
        Text {
            text: linha.detalhe
            color: linha.amigo.online ? Theme.destaque : Theme.textoSuave
            font.pixelSize: 14
        }
    }
    Rectangle {
        id: contador
        anchors { right: parent.right; rightMargin: 22; verticalCenter: parent.verticalCenter }
        visible: (linha.amigo.naoLidas ?? 0) > 0
        width: Math.max(28, numero.implicitWidth + 14); height: 28; radius: 14
        color: Theme.destaque
        Text { id: numero; anchors.centerIn: parent; text: linha.amigo.naoLidas ?? 0; color: Theme.fundo; font { pixelSize: 14; weight: Font.Bold } }
    }
    Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
}
