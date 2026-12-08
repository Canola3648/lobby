// Linha de configuração genérica (mockup: lista à direita das Configurações).
// Mostra o rótulo, o valor na cor de destaque e, abaixo, uma nota opcional.
// O que a linha faz (sim/não, escolha, link, diálogo) fica com quem a usa,
// pelo sinal "confirmado".
import QtQuick
import Lobby.Shell

AreaFocavel {
    id: linha
    property string rotulo: ""
    property string valor: ""
    property string nota: ""
    // Tamanhos: "lista" (Configurações, 17 px) ou "subtela" (páginas de 920 px, 19 px).
    property string estilo: "lista"
    // Conteúdo extra à direita (ex.: ícone do usuário).
    default property alias extra: direita.data

    readonly property bool grande: estilo === "subtela"
    width: parent ? parent.width : 600
    height: corpo.height + (grande ? 32 : 26)
    opacity: habilitado ? 1 : 0.45

    Rectangle {
        anchors.fill: parent
        color: linha.selecionado ? Theme.selecionado : "transparent"
        border { color: linha.selecionado ? Theme.destaque : "transparent"; width: 3 }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1
        color: Theme.linhaFraca
        visible: !linha.selecionado
    }

    Column {
        id: corpo
        x: linha.grande ? 18 : 16
        width: parent.width - 2 * x
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Item {
            width: parent.width
            height: Math.max(textoRotulo.height, direita.childrenRect.height)
            Text {
                id: textoRotulo
                width: parent.width - textoValor.width - direita.childrenRect.width - 24
                anchors.verticalCenter: parent.verticalCenter
                text: linha.rotulo
                color: Theme.texto
                font.pixelSize: linha.grande ? 19 : 17
                elide: Text.ElideRight
            }
            Text {
                id: textoValor
                objectName: "valor"
                anchors { right: direita.left; rightMargin: direita.childrenRect.width > 0 ? 12 : 0; verticalCenter: parent.verticalCenter }
                text: linha.valor
                color: Theme.destaque
                font.pixelSize: linha.grande ? 17 : 15
            }
            Item {
                id: direita
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                width: childrenRect.width; height: childrenRect.height
            }
        }
        Text {
            width: parent.width
            visible: linha.nota !== "" && !linha.grande
            text: linha.nota
            color: Theme.textoSecundario
            font.pixelSize: 13
            lineHeight: 1.1
            wrapMode: Text.WordWrap
        }
    }
}
