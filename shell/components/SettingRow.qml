// Linha de configuração genérica (mockup: lista à direita das Configurações).
// Mostra o rótulo, o valor na cor de destaque e, abaixo, uma nota opcional.
// O que a linha faz (sim/não, escolha, link, diálogo) fica com quem a usa,
// pelo sinal "confirmado".
import QtQuick
import Lobby.Shell

FocusableArea {
    id: row
    property string label: ""
    property string value: ""
    property string note: ""
    // Tamanhos: "lista" (Configurações, 17 px) ou "subtela" (páginas de 920 px, 19 px).
    property string rowStyle: "list"
    // Conteúdo extra à direita (ex.: ícone do usuário).
    default property alias extra: rightArea.data

    readonly property bool large: rowStyle === "subscreen"
    width: parent ? parent.width : 600
    height: body.height + (large ? 32 : 26)
    opacity: isEnabled ? 1 : 0.45

    Rectangle {
        anchors.fill: parent
        color: row.selected ? Theme.selected : "transparent"
        border { color: row.selected ? Theme.accent : "transparent"; width: 3 }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1
        color: Theme.weakLine
        visible: !row.selected
    }

    Column {
        id: body
        x: row.large ? 18 : 16
        width: parent.width - 2 * x
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Item {
            width: parent.width
            height: Math.max(labelText.height, rightArea.childrenRect.height)
            Text {
                id: labelText
                width: parent.width - valueText.width - rightArea.childrenRect.width - 24
                anchors.verticalCenter: parent.verticalCenter
                text: row.label
                color: Theme.text
                font.pixelSize: row.large ? 19 : 17
                elide: Text.ElideRight
            }
            Text {
                id: valueText
                objectName: "value"
                anchors { right: rightArea.left; rightMargin: rightArea.childrenRect.width > 0 ? 12 : 0; verticalCenter: parent.verticalCenter }
                text: row.value
                color: Theme.accent
                font.pixelSize: row.large ? 17 : 15
            }
            Item {
                id: rightArea
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                width: childrenRect.width; height: childrenRect.height
            }
        }
        Text {
            width: parent.width
            visible: row.note !== "" && !row.large
            text: row.note
            color: Theme.secondaryText
            font.pixelSize: 13
            lineHeight: 1.1
            wrapMode: Text.WordWrap
        }
    }
}
