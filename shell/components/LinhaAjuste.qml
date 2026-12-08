// Linha com valor ajustável por Esquerda/Direita (ex.: dia, hora). O valor
// aparece entre setas; o mouse clica nas setas.
import QtQuick
import Aspis.Shell

AreaFocavel {
    id: linha
    property string rotulo: ""
    property string valor: ""
    property string estilo: "subtela"
    signal ajustar(int direcao)

    capturaLados: true
    onLado: (d) => ajustar(d)
    width: parent ? parent.width : 600
    height: 60

    Rectangle {
        anchors.fill: parent
        color: linha.selecionado ? Theme.selecionado : "transparent"
        border { color: linha.selecionado ? Theme.destaque : "transparent"; width: 3 }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1; color: Theme.linhaFraca; visible: !linha.selecionado
    }
    Text {
        x: 18; anchors.verticalCenter: parent.verticalCenter
        text: linha.rotulo
        color: Theme.texto
        font.pixelSize: 19
    }
    Row {
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        spacing: 6
        Seta { texto: "‹"; onClicado: linha.ajustar(-1) }
        Text {
            width: 140
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignHCenter
            text: linha.valor
            color: Theme.destaque
            font.pixelSize: 19
        }
        Seta { texto: "›"; onClicado: linha.ajustar(1) }
    }

    component Seta: Text {
        signal clicado()
        property string texto: ""
        width: 28; height: 40
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: texto
        color: linha.selecionado ? Theme.texto : Theme.textoDesativado
        font.pixelSize: 28
        MouseArea { anchors.fill: parent; onClicked: parent.clicado() }
    }
}
