// Linha só de leitura (ex.: Endereço IP): não recebe seleção.
import QtQuick
import Aspis.Shell

Item {
    id: info
    property string rotulo: ""
    property string valor: ""
    width: parent ? parent.width : 600
    height: 50
    Text {
        x: 16; anchors.verticalCenter: parent.verticalCenter
        width: parent.width - valorTexto.width - 48
        text: info.rotulo
        color: Theme.texto
        font.pixelSize: 17
        elide: Text.ElideRight
    }
    Text {
        id: valorTexto
        objectName: "valor"
        anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
        text: info.valor
        color: Theme.textoSuave
        font.pixelSize: 15
    }
    Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linhaFraca }
}
