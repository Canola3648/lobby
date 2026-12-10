// Linha de tabela só de leitura (Estado da conexão, Teste de conexão):
// fundo alternado, rótulo à esquerda e, à direita, o valor, um ícone ou o
// indicador de carregando (valor vazio com "carregando").
import QtQuick
import Lobby.Shell

Rectangle {
    id: linha
    property string rotulo: ""
    property string valor: ""
    property url icone: ""
    property bool sombreada: false
    property bool carregando: false
    // "titulo": a primeira linha de um bloco (texto maior e claro).
    property bool titulo: false
    width: parent ? parent.width : 600
    height: titulo ? 58 : 38
    color: sombreada ? Theme.painelClaro : "transparent"

    Text {
        x: 15; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 30 - (valorTexto.visible ? valorTexto.implicitWidth + 16 : 40)
        text: linha.rotulo
        color: linha.titulo ? Theme.texto : Theme.textoSuave
        font.pixelSize: linha.titulo ? 20 : 17
        elide: Text.ElideRight
    }
    Text {
        id: valorTexto
        objectName: "valor"
        visible: !linha.carregando && linha.icone.toString() === ""
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        text: linha.valor
        color: linha.titulo ? Theme.texto : Theme.textoSuave
        font.pixelSize: linha.titulo ? 18 : 17
    }
    Icone {
        visible: !linha.carregando && linha.icone.toString() !== ""
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        width: 24; height: 20
        sourceSize: Qt.size(48, 40)
        source: linha.icone
    }
    // Carregando: oito traços girando.
    Item {
        objectName: "carregando"
        visible: linha.carregando
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        width: 22; height: 22
        Repeater {
            model: 8
            Rectangle {
                required property int index
                x: 10; y: 0; width: 2; height: 6; radius: 1
                color: Theme.texto
                opacity: 0.25 + index * 0.1
                transform: Rotation { origin.x: 1; origin.y: 11; angle: index * 45 }
            }
        }
        RotationAnimator on rotation {
            running: linha.carregando && linha.visible
            from: 0; to: 360; duration: 900; loops: Animation.Infinite
        }
    }
}
