// Diálogo do atalho Energia: modo repouso (vai para a tela de bloqueio).
// Reiniciar e Desligar chegam com a tela Energia (fase 6).
import QtQuick
import Aspis.Shell

Rectangle {
    id: dialogo
    objectName: "dialogoEnergia"
    anchors.fill: parent
    color: Qt.rgba(20 / 255, 20 / 255, 24 / 255, 0.72)

    signal fechar()
    signal modoRepouso()

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null

    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = cartao
        Qt.callLater(() => MotorFoco.selecionar(dialogo.botaoRepouso))
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }

    Connections {
        target: Entrada
        function onAcionada(acao) { if (acao === Entrada.Voltar) dialogo.fechar() }
    }
    // Clique fora do cartão fecha.
    TapHandler { onTapped: dialogo.fechar() }

    Rectangle {
        id: cartao
        anchors.centerIn: parent
        width: 560
        height: coluna.height
        color: Theme.painelClaro
        TapHandler {} // não deixa o clique atravessar

        Column {
            id: coluna
            width: parent.width
            Item {
                width: parent.width; height: textos.height + 48
                Column {
                    id: textos
                    x: 32; y: 28; width: parent.width - 64
                    spacing: 8
                    Text {
                        width: parent.width
                        text: "Ativar o modo repouso?"
                        color: Theme.texto
                        font.pixelSize: 19
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        width: parent.width
                        text: "Para sair do modo repouso, aperte o botão Home. O modo repouso também pode ser ativado nas configurações rápidas (segure o botão Home)."
                        color: "#C3C3CA"
                        font.pixelSize: 14
                        lineHeight: 1.15
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: "#50505A" }
            Row {
                width: parent.width
                height: 62
                Repeater {
                    model: [
                        { nome: "Voltar", id: "voltar" },
                        { nome: "Modo repouso", id: "repouso" }
                    ]
                    AreaFocavel {
                        id: opcao
                        required property var modelData
                        objectName: "opcao_" + modelData.id
                        width: parent.width / 2; height: parent.height
                        Component.onCompleted: if (modelData.id === "repouso") dialogo.botaoRepouso = opcao
                        onConfirmado: modelData.id === "repouso" ? dialogo.modoRepouso() : dialogo.fechar()
                        Rectangle {
                            anchors.fill: parent
                            color: opcao.selecionado ? "#2E2E33" : "transparent"
                            border { color: opcao.selecionado ? Theme.destaque : "transparent"; width: 3 }
                        }
                        Text {
                            anchors.centerIn: parent
                            text: opcao.modelData.nome
                            color: Theme.destaque
                            font.pixelSize: 18
                        }
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: "#50505A" }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                height: 48
                spacing: 32
                Text { anchors.verticalCenter: parent.verticalCenter; text: "Reiniciar"; color: "#77777F"; font.pixelSize: 15 }
                Text { anchors.verticalCenter: parent.verticalCenter; text: "Desligar"; color: "#77777F"; font.pixelSize: 15 }
            }
        }
    }

    property AreaFocavel botaoRepouso: null
}
