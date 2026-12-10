// Base visual de um item navegável: área focável + borda de seleção na cor
// de destaque (a principal pista de navegação).
import QtQuick
import Lobby.Shell

FocusableArea {
    id: root
    property alias background: background.color
    property real bolt: 6
    default property alias content: background.data

    Rectangle {
        id: background
        anchors.fill: parent
        radius: root.bolt
        color: Theme.lightPanel
    }
    Rectangle {
        objectName: "selectionEdge"
        anchors { fill: parent; margins: -5 }
        radius: root.bolt + 5
        color: "transparent"
        border { color: Theme.accent; width: 4 }
        visible: root.selected
    }
}
