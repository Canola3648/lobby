// Tela de teste da fase 1: menu lateral + grade de tiles + botões, para
// navegar com controle, teclado e mouse e ver o rodapé trocar sozinho.
import QtQuick
import Aspis.Shell

Item {
    id: tela
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    property string ultimaAcao: "—"
    property string mensagem: "Navegue com o controle, as setas ou o mouse."
    property int simulado: 0 // 0 nenhum, 1 PlayStation, 2 Nintendo

    readonly property var nomesLayout: ["Automático", "Confirma embaixo", "Confirma à direita"]

    Connections {
        target: Entrada
        function onAcionada(acao) {
            tela.ultimaAcao = tela.nomeAcao(acao)
            if (acao === Entrada.Voltar) tela.mensagem = "Voltar."
            else if (acao === Entrada.AcaoX) Entrada.layoutForcado = (Entrada.layoutForcado + 1) % 3
            else if (acao === Entrada.AcaoY) tela.trocarSimulado()
            else if (acao === Entrada.Home) tela.mensagem = "Home."
        }
    }

    function nomeAcao(acao) {
        return ["Nenhuma", "Cima", "Baixo", "Esquerda", "Direita", "Confirmar", "Voltar",
                "X", "Y", "Mais", "Menos", "L", "R", "Home"][acao] ?? String(acao)
    }

    // Sem os controles à mão: simula um PlayStation ou Nintendo para ver os glifos.
    function trocarSimulado() {
        Entrada.desconectarControle(9001)
        simulado = (simulado + 1) % 3
        if (simulado === 1) Entrada.conectarControle(9001, Entrada.PlayStation)
        else if (simulado === 2) Entrada.conectarControle(9001, Entrada.Nintendo)
    }

    // Cabeçalho
    Text {
        x: 48; y: 26
        text: "Teste de navegação"
        color: Theme.texto
        font.pixelSize: 26
    }
    Rectangle { x: 28; y: 76; width: tela.width - 56; height: 1; color: Theme.linha }

    // Menu lateral
    Column {
        id: menu
        x: 48; y: 100
        spacing: 10
        Repeater {
            model: ["Início", "Controles", "Tela", "Som", "Sistema"]
            delegate: Selecionavel {
                required property string modelData
                required property int index
                objectName: "menu" + index
                inicial: index === 0
                width: 260; height: 52
                fundo: selecionado ? Theme.painel : "transparent"
                onConfirmado: tela.mensagem = "Menu: " + modelData
                Text {
                    anchors { left: parent.left; leftMargin: 18; verticalCenter: parent.verticalCenter }
                    text: parent.parent.modelData
                    color: Theme.texto
                    font.pixelSize: 18
                }
            }
        }
    }

    // Grade de tiles
    Grid {
        id: grade
        x: 360; y: 104
        columns: 4
        spacing: 18
        Repeater {
            model: 8
            delegate: Selecionavel {
                required property int index
                objectName: "tile" + index
                width: 190; height: 150
                fundo: Qt.hsla(0.42 + index * 0.06, 0.25, 0.32, 1)
                onConfirmado: tela.mensagem = "Abriu o tile " + (index + 1) + "."
                Text {
                    anchors.centerIn: parent
                    text: String(parent.parent.index + 1)
                    color: Theme.texto
                    font.pixelSize: 40
                }
            }
        }
    }

    // Botões
    Row {
        x: 360; y: 460
        spacing: 18
        Repeater {
            model: ["Cancelar", "Apagar"]
            delegate: Selecionavel {
                required property string modelData
                width: 200; height: 52
                raio: 26
                onConfirmado: tela.mensagem = modelData + "."
                Text {
                    anchors.centerIn: parent
                    text: parent.parent.modelData
                    color: Theme.texto
                    font.pixelSize: 18
                }
            }
        }
    }

    // Estado da entrada
    Column {
        x: 360; y: 540
        spacing: 6
        Text { text: tela.mensagem; color: Theme.texto; font.pixelSize: 18 }
        Text {
            objectName: "estado"
            text: "Dispositivo: " + Entrada.nomeDispositivo + " · controles: " + Entrada.totalControles
                  + " · layout: " + tela.nomesLayout[Entrada.layoutForcado] + " · última ação: " + tela.ultimaAcao
            color: Theme.textoSecundario
            font.pixelSize: 14
        }
    }

    Rodape {
        dicas: [
            { botao: "X", texto: "Layout" },
            { botao: "Y", texto: "Simular controle" },
            { botao: "B", texto: "Voltar" },
            { botao: "A", texto: "OK" }
        ]
    }
}
