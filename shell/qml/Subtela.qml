// Página que abre por cima das Configurações (mockup: "Configurações de
// amigos"): título e uma lista de 920 px centralizada. B volta para a linha
// de onde veio.
import QtQuick
import Lobby.Shell

Rectangle {
    id: subtela
    objectName: "subtela"
    anchors.fill: parent
    color: Theme.fundo

    property string titulo: ""
    property Component componente: null
    // A tela de Configurações, para escolher/confirmar/avisar.
    property var configuracoes: null
    property int nivel: 0
    signal fechar()

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        Qt.callLater(() => { if (subtela.aberta) { MotorFoco.escopo = conteudo; MotorFoco.selecionarInicial() } })
    }
    property bool aberta: true
    Component.onDestruction: {
        aberta = false
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    readonly property bool coberta: Entrada.cartaoAberto || configuracoes && (configuracoes.painel !== null || configuracoes.dialogo !== null
                                                      || nivel < configuracoes.totalSubtelas - 1)
    Connections {
        target: Entrada
        enabled: !subtela.coberta
        function onAcionada(acao) {
            // O conteúdo pode tratar botões extras (ex.: Y = Atualizar): função acionar(acao).
            const item = carregador.item
            if (item && typeof item.acionar === "function" && item.acionar(acao)) return
            if (acao === Entrada.Voltar) subtela.fechar()
        }
    }
    Connections {
        target: MotorFoco
        enabled: !subtela.coberta
        function onAtualChanged() {
            const a = MotorFoco.atual
            if (!a) return
            for (let p = a; p; p = p.parent) {
                if (p === conteudo) {
                    const y = a.mapToItem(conteudo, 0, 0).y
                    if (y - 24 < flick.contentY) flick.contentY = Math.max(0, y - 24)
                    else if (y + a.height + 24 > flick.contentY + flick.height)
                        flick.contentY = Math.min(Math.max(0, flick.contentHeight - flick.height), y + a.height + 24 - flick.height)
                    return
                }
            }
        }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }

    Item {
        x: 28; width: parent.width - 56; height: 72
        Text {
            x: 16; anchors.verticalCenter: parent.verticalCenter
            text: subtela.titulo
            color: Theme.texto
            font { pixelSize: 22; weight: Font.Medium }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
    }
    Flickable {
        id: flick
        y: 72; width: parent.width; height: parent.height - 72 - 64
        contentHeight: conteudo.height + 42
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Behavior on contentY { NumberAnimation { duration: 120 } }
        Item {
            id: conteudo
            objectName: "conteudoSubtela"
            x: (flick.width - width) / 2; y: 18
            width: 920
            height: carregador.item ? carregador.item.height : 0
            Loader {
                id: carregador
                width: parent.width
                sourceComponent: subtela.componente
                onLoaded: if (item.width !== undefined) item.width = Qt.binding(() => conteudo.width)
            }
        }
    }
    // O conteúdo pode trocar as dicas do rodapé (propriedade "dicas").
    Rodape {
        dicas: carregador.item && carregador.item.dicas !== undefined ? carregador.item.dicas
                                                                     : [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
    }
}
