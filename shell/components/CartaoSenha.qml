// Cartão de senha (estilo do iOS): pedidos do polkit e a entrada no Serviço
// online. Aparece por cima de qualquer tela; senha errada faz o cartão
// balançar e limpa o campo (quem usa chama errou()).
import QtQuick
import Lobby.Shell

Rectangle {
    id: cartaoSenha
    objectName: "cartaoSenha"
    anchors.fill: parent
    color: Theme.veu

    property string titulo: "Senha do administrador"
    property string mensagem: ""
    property string instrucao: ""
    property string pergunta: "Insira a senha do administrador."
    property string textoCancelar: "Cancelar"
    property string textoErro: "Senha incorreta. Tente de novo."
    property bool conferindo: false
    signal enviada(string senha)
    signal cancelada()
    function limpar() {
        campo.texto = ""
        erro.visible = false
        MotorFoco.selecionar(campo)
    }
    function errou(texto) {
        campo.texto = ""
        erro.text = texto || cartaoSenha.textoErro
        erro.visible = true
        balanco.restart()
        MotorFoco.selecionar(campo)
    }

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = cartao
        Qt.callLater(() => { if (MotorFoco.escopo === cartao) MotorFoco.selecionar(campo) })
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    function enviar() {
        if (campo.texto === "" || conferindo) return
        enviada(campo.texto)
    }
    Connections {
        target: Entrada
        enabled: !Teclado.aberto
        function onAcionada(acao) {
            if (acao === Entrada.Voltar) cartaoSenha.cancelada()
            else if (acao === Entrada.Mais) cartaoSenha.enviar()
        }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true }

    Rectangle {
        id: cartao
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: deslocamento
        property real deslocamento: 0
        width: 520
        height: coluna.height + 1
        radius: 14
        color: Theme.cartao

        SequentialAnimation {
            id: balanco
            NumberAnimation { target: cartao; property: "deslocamento"; to: -18; duration: 50 }
            NumberAnimation { target: cartao; property: "deslocamento"; to: 18; duration: 70 }
            NumberAnimation { target: cartao; property: "deslocamento"; to: -12; duration: 70 }
            NumberAnimation { target: cartao; property: "deslocamento"; to: 8; duration: 60 }
            NumberAnimation { target: cartao; property: "deslocamento"; to: 0; duration: 50 }
        }

        Column {
            id: coluna
            width: parent.width
            Column {
                x: 32; width: parent.width - 64
                topPadding: 28; bottomPadding: 22
                spacing: 10
                Text {
                    width: parent.width
                    text: cartaoSenha.titulo
                    color: Theme.texto
                    font { pixelSize: 21; weight: Font.Medium }
                    horizontalAlignment: Text.AlignHCenter
                }
                Text {
                    width: parent.width
                    text: cartaoSenha.mensagem
                    visible: text !== ""
                    color: Theme.textoSuave
                    font.pixelSize: 15
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Text {
                    width: parent.width
                    text: cartaoSenha.instrucao
                    visible: text !== ""
                    color: Theme.textoSecundario
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                }
                Item { width: 1; height: 4 }
                CampoTexto {
                    id: campo
                    objectName: "campoSenhaAdmin"
                    width: parent.width
                    senha: true
                    maximo: 128
                    pergunta: cartaoSenha.pergunta
                    onEditado: erro.visible = false
                }
                Text {
                    id: erro
                    visible: false
                    width: parent.width
                    text: cartaoSenha.textoErro
                    color: Theme.erro
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divisoria }
            Row {
                width: parent.width; height: 58
                Botao {
                    objectName: "botaoCancelarSenha"
                    width: parent.width / 2
                    texto: cartaoSenha.textoCancelar
                    onConfirmado: cartaoSenha.cancelada()
                }
                Botao {
                    objectName: "botaoOkSenha"
                    width: parent.width / 2
                    texto: cartaoSenha.conferindo ? "Conferindo..." : "OK"
                    negrito: true
                    habilitado: campo.texto !== "" && !cartaoSenha.conferindo
                    onConfirmado: cartaoSenha.enviar()
                }
            }
        }
    }

    component Botao: AreaFocavel {
        id: b
        property string texto: ""
        property bool negrito: false
        height: parent.height
        opacity: habilitado ? 1 : 0.5
        Rectangle {
            anchors.fill: parent
            color: b.selecionado ? Theme.selecionado : "transparent"
            border { color: b.selecionado ? Theme.destaque : "transparent"; width: 3 }
        }
        Text {
            anchors.centerIn: parent
            text: b.texto
            color: Theme.destaque
            font { pixelSize: 18; weight: b.negrito ? Font.DemiBold : Font.Normal }
        }
    }
}
