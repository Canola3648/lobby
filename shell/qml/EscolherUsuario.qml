// "Quem vai usar o software?": aparece sempre que um jogo ou app é aberto.
// Painel embaixo, com a Home desfocada por cima. Cartão grande do usuário
// e um "+" que leva para Configurações > Usuários.
import QtQuick
import Lobby.Shell

Item {
    id: escolha
    objectName: "escolherUsuario"
    anchors.fill: parent

    signal escolhido()
    signal adicionarUsuario()
    signal fechar()

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = painel
        Qt.callLater(() => { if (MotorFoco.escopo === painel) MotorFoco.selecionar(cartaoUsuario) })
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    Connections {
        target: Entrada
        enabled: !Entrada.cartaoAberto && !Teclado.aberto
        function onAcionada(acao) { if (acao === Entrada.Voltar) escolha.fechar() }
    }

    // Clicar na parte de cima (a Home desfocada) também volta.
    MouseArea {
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: painel.top }
        acceptedButtons: Qt.AllButtons
        onClicked: escolha.fechar()
    }

    Rectangle {
        id: painel
        objectName: "painelEscolherUsuario"
        y: parent.height - height
        width: parent.width; height: 402
        color: Theme.painel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.RightButton; onClicked: escolha.fechar() }
        NumberAnimation on y { from: escolha.height; to: escolha.height - 402; duration: 160; easing.type: Easing.OutCubic }

        Text {
            x: 70; y: 0; height: 72
            verticalAlignment: Text.AlignVCenter
            text: "Quem vai usar o software?"
            color: Theme.texto
            font.pixelSize: 24
        }
        Rectangle { x: 30; y: 72; width: parent.width - 60; height: 1; color: Theme.linha }

        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 100
            spacing: 34
            AreaFocavel {
                id: cartaoUsuario
                objectName: "cartaoUsuario"
                width: 156; height: 202
                onConfirmado: escolha.escolhido()
                Rectangle {
                    anchors.fill: parent
                    color: Theme.painelClaro
                    border { color: cartaoUsuario.selecionado ? Theme.destaque : "transparent"; width: 4 }
                    Avatar {
                        x: 6; y: 6
                        tamanho: 144
                        redondo: false
                    }
                    Rectangle {
                        x: 6; y: 150; width: 144; height: 46
                        color: Theme.selecionado
                        Text {
                            anchors.centerIn: parent
                            width: parent.width - 12
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            text: Usuario.apelido
                            color: Theme.texto
                            font.pixelSize: 19
                        }
                    }
                }
            }
            AreaFocavel {
                id: botaoMais
                objectName: "adicionarUsuario"
                anchors.verticalCenter: parent.verticalCenter
                width: 64; height: 64
                onConfirmado: escolha.adicionarUsuario()
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: botaoMais.selecionado ? Theme.selecionado : "transparent"
                    border { color: botaoMais.selecionado ? Theme.destaque : Theme.textoSuave; width: botaoMais.selecionado ? 4 : 2 }
                }
                Rectangle { anchors.centerIn: parent; width: 26; height: 4; radius: 2; color: Theme.textoSuave }
                Rectangle { anchors.centerIn: parent; width: 4; height: 26; radius: 2; color: Theme.textoSuave }
            }
        }

        Rodape {
            dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
        }
    }
}
