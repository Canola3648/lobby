// Controles (atalho da Home; mockup: painel no centro). À esquerda, os
// controles conectados com o número de cada jogador; à direita, Mudar ordem,
// Procurar controles (vibra), Sincronizar novos controles (Bluetooth) e Fechar.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaControles"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal voltar()

    // Camadas: "ordem" (L + R), "sincronizar" (lista do Bluetooth) ou "".
    property string camada: ""
    property var aviso: null   // texto do diálogo de aviso

    Component.onCompleted: {
        MotorFoco.escopo = botoes
        MotorFoco.selecionar(botaoOrdem)
    }
    Component.onDestruction: if (Entrada.definindoOrdem) Entrada.finalizarOrdem()

    function abrirCamada(nome) {
        camada = nome
        // Tira o foco dos botões de trás (senão o A os aciona de novo).
        if (nome === "ordem") { MotorFoco.escopo = camadaOrdem; Entrada.iniciarOrdem() }
        if (nome === "sincronizar") Bluetooth.procurar()
    }
    function fecharCamada() {
        if (camada === "ordem") Entrada.finalizarOrdem()
        if (camada === "sincronizar") Bluetooth.pararDeProcurar()
        const anterior = camada === "ordem" ? botaoOrdem : botaoSincronizar
        camada = ""
        // Depois do evento atual: o mesmo A não pode acionar o botão de trás.
        Qt.callLater(() => { MotorFoco.escopo = botoes; MotorFoco.selecionar(anterior) })
    }
    function sincronizar() {
        if (!Bluetooth.disponivel) { aviso = "Nenhum adaptador Bluetooth foi encontrado. Controles com fio funcionam assim que são conectados."; return }
        if (!Bluetooth.ligado) Bluetooth.ligar(true)
        abrirCamada("sincronizar")
    }

    Connections {
        target: Entrada
        enabled: tela.camada === "" && tela.aviso === null && !Entrada.cartaoAberto
        function onAcionada(acao) { if (acao === Entrada.Voltar) tela.voltar() }
    }

    // --- Painel ---------------------------------------------------------------
    Rectangle {
        id: painel
        width: 1000; height: 480
        anchors { horizontalCenter: parent.horizontalCenter; verticalCenter: parent.verticalCenter; verticalCenterOffset: -32 }
        color: Theme.painelClaro

        Item {
            x: 24; width: parent.width - 48; height: 64
            Icone {
                id: icone
                x: 12; anchors.verticalCenter: parent.verticalCenter
                width: 28; height: 28
                sourceSize: Qt.size(56, 56)
                source: "qrc:/lblaunch/icones/controles.svg"
            }
            Text {
                anchors { left: icone.right; leftMargin: 12; verticalCenter: parent.verticalCenter }
                text: "Controles"
                color: Theme.texto
                font { pixelSize: 21; weight: Font.Medium }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
        }

        // Controles conectados.
        Item {
            id: esquerda
            x: 24; y: 64 + 24; width: parent.width - 48 - 360; height: parent.height - y - 24
            Rectangle { anchors { right: parent.right; top: parent.top; bottom: parent.bottom } width: 1; color: Theme.linha }
            ControlesConectados {
                anchors.centerIn: parent
                width: parent.width - 40
            }
        }

        Column {
            id: botoes
            x: parent.width - 360 + 28; width: 360 - 56
            anchors.verticalCenter: esquerda.verticalCenter
            spacing: 12
            BotaoControles {
                id: botaoOrdem
                objectName: "botaoOrdem"
                texto: "Mudar ordem dos controles"
                habilitado: Entrada.controleConectado
                onConfirmado: tela.abrirCamada("ordem")
            }
            BotaoControles {
                objectName: "botaoProcurar"
                texto: "Procurar controles"
                habilitado: Entrada.controleConectado
                onConfirmado: Entrada.vibrar()
            }
            BotaoControles {
                id: botaoSincronizar
                objectName: "botaoSincronizar"
                texto: "Sincronizar novos controles"
                onConfirmado: tela.sincronizar()
            }
            BotaoControles {
                objectName: "botaoFechar"
                texto: "Fechar"
                onConfirmado: tela.voltar()
            }
        }
    }

    Rodape {
        dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
    }

    // --- Mudar ordem ----------------------------------------------------------
    Rectangle {
        id: camadaOrdem
        objectName: "camadaOrdem"
        visible: tela.camada === "ordem"
        anchors.fill: parent
        color: Theme.fundo
        z: 5
        MouseArea { anchors.fill: parent; hoverEnabled: true }
        Connections {
            target: Entrada
            enabled: tela.camada === "ordem" && !Entrada.cartaoAberto
            function onAcionada(acao) { if (acao === Entrada.Voltar || acao === Entrada.Confirmar) tela.fecharCamada() }
        }
        Text {
            y: 110; width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "Aperte L + R no controle que vai ser o próximo jogador."
            color: Theme.texto
            font.pixelSize: 24
        }
        Text {
            y: 156; width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "Os controles que não apertarem ficam no fim, na ordem de antes."
            color: Theme.textoSecundario
            font.pixelSize: 16
        }
        ControlesConectados {
            anchors.centerIn: parent
            width: 1000
            semNumero: "L + R"
        }
        Rodape { dicas: [{ botao: "A", texto: "Pronto" }] }
    }

    // --- Sincronizar ----------------------------------------------------------
    Rectangle {
        id: camadaSinc
        objectName: "camadaSincronizar"
        visible: tela.camada === "sincronizar"
        anchors.fill: parent
        color: Theme.veu
        z: 5
        readonly property var achados: Bluetooth.dispositivos.filter(d => d.tipo === "controle" && !d.conectado)
        onVisibleChanged: if (visible) Qt.callLater(() => { MotorFoco.escopo = listaSinc; MotorFoco.selecionarInicial() })
        MouseArea { anchors.fill: parent; hoverEnabled: true }
        Connections {
            target: Entrada
            enabled: tela.camada === "sincronizar" && tela.aviso === null && !Entrada.cartaoAberto
            function onAcionada(acao) { if (acao === Entrada.Voltar) tela.fecharCamada() }
        }
        Connections {
            target: Bluetooth
            enabled: tela.camada === "sincronizar"
            function onOperacaoConcluida(ok, mensagem) {
                if (ok) tela.fecharCamada()
                else tela.aviso = mensagem
            }
        }
        Rectangle {
            width: 760; height: 520
            anchors.centerIn: parent
            color: Theme.cartao
            Column {
                x: 40; y: 32; width: parent.width - 80
                spacing: 10
                Text { text: "Sincronizar novos controles"; color: Theme.texto; font.pixelSize: 22 }
                Text {
                    width: parent.width
                    text: "Coloque o controle no modo de pareamento (normalmente segurando o botão de sincronizar até a luz piscar). "
                          + "Controles com fio funcionam assim que são conectados."
                    color: Theme.textoSecundario
                    font.pixelSize: 15
                    wrapMode: Text.WordWrap
                }
                Text {
                    topPadding: 8
                    text: Bluetooth.ocupado ? "Conectando..." : Bluetooth.procurando ? "Procurando controles..." : "Busca encerrada."
                    color: Theme.textoSuave
                    font.pixelSize: 16
                }
                Column {
                    id: listaSinc
                    width: parent.width
                    Repeater {
                        model: tela.camada === "sincronizar" ? camadaSinc.achados : []
                        LinhaConfiguracao {
                            required property var modelData
                            rotulo: modelData.nome
                            valor: modelData.pareado ? "Pareado" : ""
                            habilitado: !Bluetooth.ocupado
                            onConfirmado: Bluetooth.conectar(modelData.caminho)
                        }
                    }
                    LinhaConfiguracao {
                        rotulo: "Procurar de novo"
                        visible: !Bluetooth.procurando
                        onConfirmado: Bluetooth.procurar()
                    }
                }
            }
        }
        Rodape { dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "Conectar" }] }
    }

    Loader {
        anchors.fill: parent
        active: tela.aviso !== null
        z: 7
        sourceComponent: DialogoConfirmacao {
            texto: tela.aviso
            textoOk: ""
            onOk: tela.aviso = null
            onCancelar: tela.aviso = null
        }
    }

    // --- Componentes ----------------------------------------------------------
    component BotaoControles: AreaFocavel {
        id: botao
        property string texto
        width: parent.width; height: 54
        opacity: habilitado ? 1 : 0.45
        Rectangle {
            anchors.fill: parent
            color: botao.selecionado ? Theme.fundo : "transparent"
            border { color: botao.selecionado ? Theme.destaque : "transparent"; width: 3 }
        }
        Text {
            x: 14; anchors.verticalCenter: parent.verticalCenter
            text: botao.texto
            color: Theme.destaque
            font.pixelSize: 16
        }
    }

    // Os controles lado a lado, com a silhueta e o número do jogador.
    component ControlesConectados: Item {
        id: conectados
        property string semNumero: ""
        height: 220
        Row {
            anchors.centerIn: parent
            spacing: 28
            visible: Entrada.controles.length > 0
            Repeater {
                model: Entrada.controles
                Column {
                    objectName: "controle_" + modelData.id
                    required property var modelData
                    spacing: 10
                    width: 150
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 44; height: 44; radius: 22
                        color: modelData.jogador > 0 ? Theme.destaque : "transparent"
                        border { color: modelData.jogador > 0 ? Theme.destaque : Theme.textoDesativado; width: 2 }
                        Text {
                            objectName: "numeroJogador"
                            anchors.centerIn: parent
                            text: modelData.jogador > 0 ? "P" + modelData.jogador : conectados.semNumero
                            color: modelData.jogador > 0 ? Theme.fundo : Theme.textoSecundario
                            font { pixelSize: modelData.jogador > 0 ? 17 : 11; weight: Font.Bold }
                        }
                    }
                    Icone {
                        anchors.horizontalCenter: parent.horizontalCenter
                        width: 112; height: 64
                        sourceSize: Qt.size(224, 128)
                        source: "qrc:/lblaunch/dispositivos/" + (modelData.familia === "generico" ? "xbox" : modelData.familia) + ".svg"
                    }
                    Text {
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.nome
                        color: Theme.textoSuave
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                    }
                }
            }
        }
        Column {
            anchors.centerIn: parent
            visible: Entrada.controles.length === 0
            spacing: 14
            Icone {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 112; height: 64
                sourceSize: Qt.size(224, 128)
                source: "qrc:/lblaunch/dispositivos/teclado.svg"
            }
            Text {
                objectName: "semControles"
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Nenhum controle conectado. O teclado e o mouse continuam funcionando."
                color: Theme.textoSecundario
                font.pixelSize: 14
            }
        }
    }
}
