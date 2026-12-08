// Diálogo de confirmação (mockup: "Emitir novo ID", "Apagar histórico").
// Com textoOk vazio vira aviso de um botão só (OK). Com "imagem" (ícone de
// um jogo), o ícone vai à esquerda com o avatar no canto e o texto à
// direita, alinhado à esquerda (ex.: "Fechar o software?").
import QtQuick
import Lobby.Shell

Rectangle {
    id: dialogo
    objectName: "dialogoConfirmacao"
    anchors.fill: parent
    color: Theme.veu

    property string texto: ""
    property string textoOk: ""
    property string textoCancelar: "Cancelar"
    property string subtitulo: ""
    property string imagem: ""
    property color corImagem: "transparent"
    readonly property bool comImagem: imagem !== "" || corImagem.a > 0
    // Começar no botão de confirmar (fechar jogo), e não no Cancelar.
    property bool focoNoOk: false
    readonly property bool soAviso: textoOk === ""
    signal ok()
    signal cancelar()

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = cartao
        // Só se ainda estiver aberto (o mesmo botão pode fechá-lo antes).
        Qt.callLater(() => { if (MotorFoco.escopo === cartao) MotorFoco.selecionar(botaoPadrao) })
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    Connections {
        target: Entrada
        enabled: !AgentePolkit.pedindo
        function onAcionada(acao) { if (acao === Entrada.Voltar) dialogo.cancelar() }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true }

    Rectangle {
        id: cartao
        anchors.centerIn: parent
        width: dialogo.comImagem ? 770 : 560
        height: coluna.height
        color: Theme.cartao
        Column {
            id: coluna
            width: parent.width
            Item {
                width: parent.width; height: dialogo.comImagem ? 270 : Math.max(140, mensagem.height + 64)
                // Ícone do jogo com o avatar de quem está usando.
                Rectangle {
                    id: quadroImagem
                    visible: dialogo.comImagem
                    x: 60; anchors.verticalCenter: parent.verticalCenter
                    width: 170; height: 170
                    color: dialogo.corImagem
                    Image {
                        anchors.centerIn: parent
                        width: 120; height: 120
                        sourceSize: Qt.size(240, 240)
                        fillMode: Image.PreserveAspectFit
                        source: dialogo.imagem
                    }
                    Avatar {
                        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: -14 }
                        tamanho: 48
                        border { color: Theme.cartao; width: 3 }
                    }
                }
                Column {
                    x: dialogo.comImagem ? quadroImagem.x + quadroImagem.width + 70 : 32
                    width: dialogo.comImagem ? parent.width - x - 48 : parent.width - 64
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Text {
                        id: mensagem
                        objectName: "mensagem"
                        width: parent.width
                        text: dialogo.texto
                        color: Theme.texto
                        font.pixelSize: dialogo.comImagem ? 21 : 18
                        lineHeight: 1.15
                        horizontalAlignment: dialogo.comImagem ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        objectName: "subtitulo"
                        visible: dialogo.subtitulo !== ""
                        width: parent.width
                        text: dialogo.subtitulo
                        color: Theme.textoSuave
                        font.pixelSize: 16
                        horizontalAlignment: dialogo.comImagem ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divisoria }
            Row {
                width: parent.width; height: dialogo.comImagem ? 72 : 62
                BotaoDoDialogo {
                    id: botaoCancelar
                    objectName: "botaoCancelar"
                    visible: !dialogo.soAviso
                    width: parent.width / 2
                    texto: dialogo.textoCancelar
                    onConfirmado: dialogo.cancelar()
                }
                BotaoDoDialogo {
                    id: botaoOk
                    objectName: "botaoOk"
                    width: dialogo.soAviso ? parent.width : parent.width / 2
                    texto: dialogo.soAviso ? "OK" : dialogo.textoOk
                    onConfirmado: dialogo.soAviso ? dialogo.cancelar() : dialogo.ok()
                }
            }
        }
    }
    // Confirmações começam no Cancelar, como no mockup; aviso no OK.
    readonly property AreaFocavel botaoPadrao: soAviso || focoNoOk ? botaoOk : botaoCancelar

    component BotaoDoDialogo: AreaFocavel {
        id: b
        property string texto: ""
        height: parent.height
        Rectangle {
            anchors.fill: parent
            color: b.selecionado ? Theme.selecionado : "transparent"
            border { color: b.selecionado ? Theme.destaque : "transparent"; width: 3 }
        }
        Text { anchors.centerIn: parent; text: b.texto; color: Theme.destaque; font.pixelSize: dialogo.comImagem ? 21 : 18 }
    }
}
