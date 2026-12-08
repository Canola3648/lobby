// Tela de bloqueio: "Em destaque" à esquerda, botão Home no centro e
// "Continuar". Para entrar: apertar o mesmo botão três vezes.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaBloqueio"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal desbloqueado()
    signal abrirDestaque()

    // 0 = parada; 1 = pedindo os três toques.
    property int etapa: 0
    property int toques: 0
    property int ultimaAcao: -1

    // Conteúdo provisório até as Novidades existirem (fase 6).
    readonly property var destaques: [
        { etiqueta: "Notícias", titulo: "[Título da notícia]", cor: "#8A3B5C" },
        { etiqueta: "Já disponível", titulo: "[Nome do jogo]", cor: "#2F5FA8" },
        { etiqueta: "Atualização", titulo: "[Novidade do sistema]", cor: "#3E6B3A" }
    ]

    // Valor usado para cliques do mouse no botão Home.
    readonly property int cliqueHome: 1000

    function continuar() { etapa = 1; toques = 0; ultimaAcao = -1 }
    function dormirDeNovo() { etapa = 0; toques = 0; ultimaAcao = -1 }
    function apertar(acao) {
        if (acao === ultimaAcao) toques += 1
        else { ultimaAcao = acao; toques = 1 }
        if (toques >= 3) { toques = 0; desbloqueado() }
    }

    Component.onCompleted: MotorFoco.escopo = tela

    Connections {
        target: Entrada
        function onAcionada(acao) {
            if (tela.etapa === 0) {
                if (acao === Entrada.Confirmar) tela.continuar()
                else if (acao === Entrada.AcaoY) tela.abrirDestaque()
            } else {
                if (acao === Entrada.Voltar) tela.dormirDeNovo()
                else tela.apertar(acao)
            }
        }
    }

    BarraStatus {
        anchors { right: parent.right; rightMargin: 48 }
        y: (88 - height) / 2
    }

    component BotaoHome: Rectangle {
        width: 124; height: 124; radius: 62
        color: "transparent"
        border { color: Theme.texto; width: 6 }
        Image {
            anchors.centerIn: parent
            width: 58; height: 58
            sourceSize: Qt.size(116, 116)
            source: "qrc:/lblaunch/icones/home.svg"
        }
    }

    // Etapa 0: parada
    Item {
        anchors.fill: parent
        visible: tela.etapa === 0

        Rectangle {
            width: 300; height: parent.height
            color: "#1E1E22"
            Column {
                x: 28; y: 28
                spacing: 14
                Repeater {
                    model: tela.destaques
                    Row {
                        required property var modelData
                        spacing: 14
                        Rectangle {
                            width: 220; height: 168
                            color: parent.modelData.cor
                            Column {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 14 }
                                spacing: 4
                                Text {
                                    text: parent.parent.parent.modelData.etiqueta.toUpperCase()
                                    color: Qt.rgba(1, 1, 1, 0.85)
                                    font { pixelSize: 12; letterSpacing: 0.5 }
                                }
                                Text {
                                    width: parent.width
                                    elide: Text.ElideRight
                                    text: parent.parent.parent.modelData.titulo
                                    color: "white"
                                    font { pixelSize: 18; weight: Font.Bold }
                                }
                            }
                        }
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 8; height: 8; radius: 4
                            color: Theme.destaque
                        }
                    }
                }
            }
            Row {
                x: 28; y: parent.height - 26 - height
                spacing: 10
                Glifo { botao: "Y"; tamanho: 30; corTexto: "#1E1E22"; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "Em destaque"; color: Theme.texto; font.pixelSize: 22 }
                TapHandler { onTapped: tela.abrirDestaque() }
            }
        }

        BotaoHome {
            objectName: "botaoHomeParado"
            x: 300 + (parent.width - 300 - width) / 2; y: 252
            TapHandler { onTapped: tela.continuar() }
        }
        Row {
            x: 300 + (parent.width - 300 - width) / 2; y: parent.height - 26 - height
            spacing: 10
            Glifo { botao: "A"; tamanho: 30; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "Continuar"; color: Theme.texto; font.pixelSize: 22 }
            TapHandler { onTapped: tela.continuar() }
        }
    }

    // Etapa 1: três toques
    Item {
        anchors.fill: parent
        visible: tela.etapa === 1

        BotaoHome {
            objectName: "botaoHomeDesbloqueio"
            x: (parent.width - width) / 2; y: 252
            TapHandler { onTapped: tela.apertar(tela.cliqueHome) }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: pontos.y - 12 - height
            text: "Aperte o mesmo botão três vezes."
            color: Theme.texto
            font.pixelSize: 24
        }
        Row {
            id: pontos
            objectName: "pontos"
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - 40 - height
            spacing: 14
            Repeater {
                model: 3
                Rectangle {
                    required property int index
                    width: 14; height: 14; radius: 7
                    color: index < tela.toques ? Theme.texto : "transparent"
                    border { color: Theme.texto; width: 2 }
                }
            }
        }
        Row {
            x: 28; y: parent.height - 26 - height
            spacing: 8
            Glifo { botao: "B"; tamanho: 24; anchors.verticalCenter: parent.verticalCenter }
            Text { text: "Voltar"; color: Theme.texto; font.pixelSize: 18 }
            TapHandler { onTapped: tela.dormirDeNovo() }
        }
    }
}
