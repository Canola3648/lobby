// Cartuchos digitais (mockup): todos os jogos e apps instalados, não só os
// 12 da Home, como cartuchos quadrados. A inicia (pede quem vai usar), +
// abre as Opções do software, Y troca a ordem (uso recente ou nome).
// "Não consegue encontrar um software?" explica de onde vêm os cartuchos.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaCartuchos"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal voltar()
    signal iniciarJogo(int indice)    // índice em Biblioteca.jogos
    signal abrirOpcoes(int indice)

    // Falso com um diálogo, as Opções ou o "Quem vai usar" por cima.
    property bool ativa: true
    property bool porNome: false
    property bool ajudaAberta: false
    readonly property var cartuchos: {
        const lista = Biblioteca.jogos.map((j, i) => Object.assign({ indice: i }, j))
        return porNome ? lista.sort((a, b) => a.nome.localeCompare(b.nome)) : lista
    }
    property string idAtual: ""
    readonly property var atual: cartuchos.find(c => c.id === idAtual) ?? null

    function selecionar(id) {
        for (let i = 0; i < grade.count; ++i)
            if (grade.itemAt(i).cartucho.id === id) { MotorFoco.selecionar(grade.itemAt(i)); return }
        if (grade.count > 0) MotorFoco.selecionar(grade.itemAt(0))
        else MotorFoco.selecionar(botaoAjuda)
    }
    Component.onCompleted: {
        MotorFoco.escopo = conteudo
        selecionar("")
    }
    // A lista mudou (ordem, jogo instalado ou removido): fica no mesmo cartucho.
    onCartuchosChanged: Qt.callLater(() => selecionar(idAtual))

    Connections {
        target: Entrada
        enabled: tela.ativa && !tela.ajudaAberta && !AgentePolkit.pedindo
        function onAcionada(acao) {
            if (acao === Entrada.Voltar) tela.voltar()
            else if (acao === Entrada.AcaoY) tela.porNome = !tela.porNome
            else if (acao === Entrada.Mais && tela.atual && MotorFoco.atual && MotorFoco.atual.cartucho !== undefined)
                tela.abrirOpcoes(tela.atual.indice)
        }
    }

    Item {
        x: 28; width: parent.width - 56; height: 72
        Icone {
            id: icone
            x: 16; anchors.verticalCenter: parent.verticalCenter
            width: 28; height: 28
            sourceSize: Qt.size(56, 56)
            source: "qrc:/lblaunch/icones/cartuchos.svg"
        }
        Text {
            anchors { left: icone.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
            text: "Cartuchos digitais"
            color: Theme.texto
            font { pixelSize: 22; weight: Font.Medium }
        }
        Row {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            spacing: 10
            Text { anchors.verticalCenter: parent.verticalCenter; text: Usuario.apelido; color: Theme.texto; font.pixelSize: 15 }
            Avatar { tamanho: 32 }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
    }

    Item {
        id: conteudo
        anchors.fill: parent

        Text {
            objectName: "resumo"
            x: 120; y: 72 + 18
            text: (tela.porNome ? "Nome (A–Z)" : "Uso (mais recentes)") + "  |  Todos (" + tela.cartuchos.length + ")"
            color: Theme.textoSuave
            font.pixelSize: 14
        }

        Flickable {
            id: flick
            x: 120; y: 72 + 52; width: parent.width - 240; height: 2 * (150 + 18) + 40
            contentHeight: gradeVisual.height + 4
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Behavior on contentY { NumberAnimation { duration: 120 } }
            Grid {
                id: gradeVisual
                y: 4
                columns: 6; spacing: 18
                Repeater {
                    id: grade
                    model: tela.cartuchos
                    AreaFocavel {
                        id: cartao
                        required property var modelData
                        required property int index
                        readonly property var cartucho: modelData
                        objectName: "cartucho" + index
                        width: 150; height: 150
                        onSelecionadoChanged: if (selecionado) {
                            tela.idAtual = modelData.id
                            if (y < flick.contentY) flick.contentY = y
                            else if (y + height + 8 > flick.contentY + flick.height) flick.contentY = y + height + 8 - flick.height
                        }
                        onConfirmado: tela.iniciarJogo(modelData.indice)
                        Rectangle {
                            anchors.fill: parent
                            color: cartao.modelData.cor
                            Image {
                                anchors.centerIn: parent
                                width: 96; height: 96
                                visible: cartao.modelData.icone !== ""
                                source: cartao.modelData.icone
                                sourceSize: Qt.size(192, 192)
                                fillMode: Image.PreserveAspectFit
                                asynchronous: true
                            }
                            Text {
                                visible: cartao.modelData.icone === ""
                                anchors.centerIn: parent
                                width: parent.width - 20
                                horizontalAlignment: Text.AlignHCenter
                                text: cartao.modelData.nome
                                color: "white"
                                font { pixelSize: 18; weight: Font.Bold }
                                wrapMode: Text.WordWrap
                                maximumLineCount: 3
                                elide: Text.ElideRight
                            }
                        }
                        // Jogo aberto agora.
                        Rectangle {
                            visible: cartao.modelData.id === Execucao.idAtivo
                            anchors { left: parent.left; bottom: parent.bottom; margins: 6 }
                            width: emUso.width + 16; height: 22; radius: 11
                            color: Theme.destaque
                            Text { id: emUso; anchors.centerIn: parent; text: "Em uso"; color: Theme.fundo; font { pixelSize: 12; weight: Font.Bold } }
                        }
                        Rectangle {
                            anchors.fill: parent; anchors.margins: -4
                            color: "transparent"
                            border { color: cartao.selecionado ? Theme.destaque : "transparent"; width: 4 }
                        }
                    }
                }
            }
        }

        Text {
            objectName: "nomeCartucho"
            x: 120; y: flick.y + Math.min(flick.height, gradeVisual.height + 4) + 14
            text: tela.atual && MotorFoco.atual && MotorFoco.atual.cartucho !== undefined ? tela.atual.nome : ""
            color: Theme.destaque
            font.pixelSize: 16
        }
        Text {
            visible: tela.cartuchos.length === 0
            anchors { horizontalCenter: parent.horizontalCenter }
            y: 260
            text: "Nenhum jogo ou app instalado."
            color: Theme.textoSecundario
            font.pixelSize: 18
        }

        AreaFocavel {
            id: botaoAjuda
            objectName: "botaoAjuda"
            anchors.horizontalCenter: parent.horizontalCenter
            y: flick.y + flick.height + 70
            width: textoAjuda.width + 80; height: 48
            onConfirmado: tela.ajudaAberta = true
            Rectangle {
                anchors.fill: parent
                color: botaoAjuda.selecionado ? Theme.selecionado : "transparent"
                border { color: botaoAjuda.selecionado ? Theme.destaque : Theme.texto; width: botaoAjuda.selecionado ? 3 : 2 }
            }
            Text { id: textoAjuda; anchors.centerIn: parent; text: "Não consegue encontrar um software?"; color: Theme.texto; font.pixelSize: 16 }
        }
    }

    Rodape {
        dicas: MotorFoco.atual && MotorFoco.atual.cartucho !== undefined
               ? [{ botao: "+", texto: "Opções" }, { botao: "Y", texto: "Ordenar" }, { botao: "B", texto: "Voltar" },
                  { botao: "A", texto: tela.atual && tela.atual.id === Execucao.idAtivo ? "Continuar" : "Iniciar" }]
               : [{ botao: "Y", texto: "Ordenar" }, { botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
    }

    Loader {
        anchors.fill: parent
        active: tela.ajudaAberta
        z: 7
        sourceComponent: DialogoConfirmacao {
            texto: "Os cartuchos são os jogos e apps instalados no sistema que se apresentam como jogo "
                   + "(categoria Game ou Emulator do arquivo .desktop).\n\n"
                   + "Para aparecer aqui, instale o jogo pelo apt, Flatpak ou Steam. Um jogo próprio aparece "
                   + "ao criar um atalho .desktop em ~/.local/share/applications."
            textoOk: ""
            onOk: tela.ajudaAberta = false
            onCancelar: tela.ajudaAberta = false
        }
    }
}
