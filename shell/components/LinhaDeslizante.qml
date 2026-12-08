// Linha com barra (volume, brilho): Esquerda/Direita mudam o valor em
// "passo"; o mouse clica ou arrasta na barra; a roda também ajusta.
import QtQuick
import Lobby.Shell

AreaFocavel {
    id: linha
    property string rotulo: ""
    property string nota: ""
    property int valor: 0        // 0..100
    property int passo: 5
    // Largura da barra; -1 = automática (até 300 px, sem cobrir o rótulo).
    property int larguraTrilho: -1
    signal mudar(int novo)

    capturaLados: true
    width: parent ? parent.width : 600
    height: corpo.height + 26
    opacity: habilitado ? 1 : 0.45
    onLado: (d) => linha.mudar(Math.max(0, Math.min(100, linha.valor + d * linha.passo)))

    Rectangle {
        anchors.fill: parent
        color: linha.selecionado ? Theme.selecionado : "transparent"
        border { color: linha.selecionado ? Theme.destaque : "transparent"; width: 3 }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1; color: Theme.linhaFraca; visible: !linha.selecionado
    }
    Column {
        id: corpo
        x: 16; width: parent.width - 32
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Item {
            width: parent.width; height: 28
            Text {
                id: rotuloTexto
                anchors.verticalCenter: parent.verticalCenter
                text: linha.rotulo
                color: Theme.texto
                font.pixelSize: 17
            }
            Text {
                id: pct
                objectName: "valor"
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                width: 48
                horizontalAlignment: Text.AlignRight
                text: linha.valor + "%"
                color: Theme.destaque
                font.pixelSize: 15
            }
            Item {
                id: trilho
                anchors { right: pct.left; rightMargin: 16; verticalCenter: parent.verticalCenter }
                // Até 300 px, sem nunca passar por cima do rótulo (painéis estreitos).
                width: linha.larguraTrilho > 0 ? linha.larguraTrilho
                       : Math.max(80, Math.min(300, parent.width - rotuloTexto.implicitWidth - pct.width - 40))
                height: 28
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width; height: 6; radius: 3
                    color: Theme.linha
                    Rectangle { width: parent.width * linha.valor / 100; height: parent.height; radius: 3; color: Theme.destaque }
                }
                Rectangle {
                    x: trilho.width * linha.valor / 100 - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 18; height: 18; radius: 9
                    color: Theme.texto
                    border { color: Theme.destaque; width: linha.selecionado ? 3 : 0 }
                }
                MouseArea {
                    anchors.fill: parent
                    function aplicar(mx) { linha.mudar(Math.round(Math.max(0, Math.min(1, mx / width)) * 100)) }
                    onPressed: (e) => aplicar(e.x)
                    onPositionChanged: (e) => { if (pressed) aplicar(e.x) }
                    onWheel: (e) => linha.mudar(Math.max(0, Math.min(100, linha.valor + (e.angleDelta.y > 0 ? 1 : -1) * linha.passo)))
                }
            }
        }
        Text {
            width: parent.width
            visible: linha.nota !== ""
            text: linha.nota
            color: Theme.textoSecundario
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }
}
