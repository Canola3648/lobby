// Painel de escolha que sobe de baixo (mockup: "Quem pode ver..."): lista de
// opções com a atual marcada. A escolhe e fecha; B fecha sem mudar.
import QtQuick
import Lobby.Shell

Rectangle {
    id: painel
    objectName: "painelEscolha"
    anchors.fill: parent
    color: Theme.veu

    property string titulo: ""
    property string nota: ""
    property var opcoes: []
    property int atual: 0
    signal escolher(int indice)
    signal fechar()

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = folha
        Qt.callLater(() => {
            if (MotorFoco.escopo !== folha) return
            const item = repetidor.itemAt(Math.max(0, painel.atual))
            if (item) MotorFoco.selecionar(item)
        })
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    Connections {
        target: Entrada
        enabled: !AgentePolkit.pedindo
        function onAcionada(acao) { if (acao === Entrada.Voltar) painel.fechar() }
    }
    // Bloqueia clique e passagem do mouse nos itens de trás.
    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: painel.fechar() }

    Rectangle {
        id: folha
        x: 0; y: 250; width: parent.width; height: parent.height - y
        color: Theme.cartao
        MouseArea { anchors.fill: parent; hoverEnabled: true }

        Item {
            id: topo
            x: 28; width: parent.width - 56
            height: Math.max(64, textos.height + 24)
            Column {
                id: textos
                x: 16; y: 14; width: parent.width - 32
                spacing: 4
                Text { text: painel.titulo; color: Theme.texto; font.pixelSize: 20; width: parent.width; elide: Text.ElideRight }
                Text {
                    visible: painel.nota !== ""
                    width: parent.width
                    text: painel.nota
                    color: Theme.textoSuave
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.divisoria }
        }

        Flickable {
            id: lista
            x: (parent.width - width) / 2; y: topo.height + 20
            width: 820; height: parent.height - y - 64
            contentHeight: coluna.height
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: coluna
                width: parent.width
                Repeater {
                    id: repetidor
                    model: painel.opcoes
                    AreaFocavel {
                        id: opcao
                        required property var modelData
                        required property int index
                        objectName: "opcao_" + index
                        width: coluna.width; height: 56
                        onConfirmado: painel.escolher(index)
                        onSelecionadoChanged: if (selecionado) painel.garantirVisivel(opcao)
                        Rectangle {
                            anchors.fill: parent
                            color: opcao.selecionado ? Theme.selecionado : "transparent"
                            border { color: opcao.selecionado ? Theme.destaque : "transparent"; width: 3 }
                        }
                        Rectangle {
                            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                            height: 1; color: Theme.divisoria; visible: !opcao.selecionado
                        }
                        Text {
                            x: 18; anchors.verticalCenter: parent.verticalCenter
                            width: parent.width - 80
                            text: opcao.modelData
                            color: opcao.index === painel.atual ? Theme.destaque : Theme.texto
                            font.pixelSize: 19
                            elide: Text.ElideRight
                        }
                        Rectangle {
                            visible: opcao.index === painel.atual
                            anchors { right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter }
                            width: 26; height: 26; radius: 13
                            color: Theme.destaque
                            Text { anchors.centerIn: parent; text: "✓"; color: Theme.fundo; font { pixelSize: 15; weight: Font.Bold } }
                        }
                    }
                }
            }
        }

        Rodape { dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }] }
    }

    function garantirVisivel(item) {
        const y = item.mapToItem(coluna, 0, 0).y
        if (y < lista.contentY) lista.contentY = y
        else if (y + item.height > lista.contentY + lista.height) lista.contentY = y + item.height - lista.height
    }
}
