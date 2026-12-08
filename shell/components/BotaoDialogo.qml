// Botão de diálogo (ex.: Agora não / Tornar administrador, Começar).
import QtQuick
import Lobby.Shell

AreaFocavel {
    id: botao
    property string texto: ""
    property bool principal: false
    height: 52
    opacity: habilitado ? 1 : 0.5

    Rectangle {
        anchors.fill: parent
        color: botao.principal || botao.selecionado ? Theme.painel : "transparent"
        border {
            color: botao.selecionado ? Theme.destaque : (botao.principal ? Theme.destaque : Theme.textoDesativado)
            width: botao.selecionado ? 3 : 2
        }
    }
    Text {
        anchors.centerIn: parent
        text: botao.texto
        color: botao.principal ? Theme.destaque : Theme.texto
        font.pixelSize: 17
    }
}
