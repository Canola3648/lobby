// Diálogo de confirmação (mockup: "Emitir novo ID", "Apagar histórico").
// Com textoOk vazio vira aviso de um botão só (OK).
import QtQuick
import Aspis.Shell

Rectangle {
    id: dialogo
    objectName: "dialogoConfirmacao"
    anchors.fill: parent
    color: Theme.veu

    property string texto: ""
    property string textoOk: ""
    property string textoCancelar: "Cancelar"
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
        width: 560
        height: coluna.height
        color: Theme.cartao
        Column {
            id: coluna
            width: parent.width
            Item {
                width: parent.width; height: Math.max(140, mensagem.height + 64)
                Text {
                    id: mensagem
                    objectName: "mensagem"
                    x: 32; width: parent.width - 64
                    anchors.verticalCenter: parent.verticalCenter
                    text: dialogo.texto
                    color: Theme.texto
                    font.pixelSize: 18
                    lineHeight: 1.15
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divisoria }
            Row {
                width: parent.width; height: 62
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
    readonly property AreaFocavel botaoPadrao: soAviso ? botaoOk : botaoCancelar

    component BotaoDoDialogo: AreaFocavel {
        id: b
        property string texto: ""
        height: parent.height
        Rectangle {
            anchors.fill: parent
            color: b.selecionado ? Theme.selecionado : "transparent"
            border { color: b.selecionado ? Theme.destaque : "transparent"; width: 3 }
        }
        Text { anchors.centerIn: parent; text: b.texto; color: Theme.destaque; font.pixelSize: 18 }
    }
}
