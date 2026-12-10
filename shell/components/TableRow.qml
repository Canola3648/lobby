// Linha de tabela só de leitura (Estado da conexão, Teste de conexão):
// fundo alternado, rótulo à esquerda e, à direita, o valor, um ícone ou o
// indicador de carregando (valor vazio com "carregando").
import QtQuick
import Lobby.Shell

Rectangle {
    id: row
    property string label: ""
    property string value: ""
    property url icon: ""
    property bool shaded: false
    property bool loading: false
    // "titulo": a primeira linha de um bloco (texto maior e claro).
    property bool title: false
    width: parent ? parent.width : 600
    height: title ? 58 : 38
    color: shaded ? Theme.lightPanel : "transparent"

    Text {
        x: 15; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - 30 - (textValue.visible ? textValue.implicitWidth + 16 : 40)
        text: row.label
        color: row.title ? Theme.text : Theme.softText
        font.pixelSize: row.title ? 20 : 17
        elide: Text.ElideRight
    }
    Text {
        id: textValue
        objectName: "value"
        visible: !row.loading && row.icon.toString() === ""
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        text: row.value
        color: row.title ? Theme.text : Theme.softText
        font.pixelSize: row.title ? 18 : 17
    }
    Icon {
        visible: !row.loading && row.icon.toString() !== ""
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        width: 24; height: 20
        sourceSize: Qt.size(48, 40)
        source: row.icon
    }
    // Carregando: oito traços girando.
    Item {
        objectName: "loading"
        visible: row.loading
        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
        width: 22; height: 22
        Repeater {
            model: 8
            Rectangle {
                required property int index
                x: 10; y: 0; width: 2; height: 6; radius: 1
                color: Theme.text
                opacity: 0.25 + index * 0.1
                transform: Rotation { origin.x: 1; origin.y: 11; angle: index * 45 }
            }
        }
        RotationAnimator on rotation {
            running: row.loading && row.visible
            from: 0; to: 360; duration: 900; loops: Animation.Infinite
        }
    }
}
