// Base visual de um item navegável: área focável + borda de seleção na cor
// de destaque (a principal pista de navegação).
import QtQuick
import Aspis.Shell

AreaFocavel {
    id: raiz
    property alias fundo: fundo.color
    property real raio: 6
    default property alias conteudo: fundo.data

    Rectangle {
        id: fundo
        anchors.fill: parent
        radius: raiz.raio
        color: Theme.painelClaro
    }
    Rectangle {
        objectName: "bordaSelecao"
        anchors { fill: parent; margins: -5 }
        radius: raiz.raio + 5
        color: "transparent"
        border { color: Theme.destaque; width: 4 }
        visible: raiz.selecionado
    }
}
