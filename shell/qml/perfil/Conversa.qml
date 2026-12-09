// Conversa com um amigo (subtela da Página do usuário): as últimas mensagens
// em balões (as minhas à direita) e o campo para escrever embaixo. O texto
// vem do teclado da tela (controle) ou do teclado físico.
import QtQuick
import Lobby.Shell

Column {
    id: conversa
    objectName: "conversa"
    property var tela
    property string idAmigo: ""
    property var mensagens: []
    readonly property var amigo: { Social.amigos; return Social.amigo(idAmigo) }
    width: parent ? parent.width : 920
    spacing: 14

    function atualizar() { Social.pedirHistorico(idAmigo); Social.marcarLido(idAmigo) }
    Component.onCompleted: atualizar()
    Connections {
        target: Social
        function onHistoricoChegou(id, lista) { if (id === conversa.idAmigo) conversa.mensagens = lista }
        function onMensagemRecebida(id) { if (id === conversa.idAmigo) conversa.atualizar() }
        function onMensagemMudou(id) { if (id === conversa.idAmigo) Social.pedirHistorico(conversa.idAmigo) }
    }
    function enviar() {
        if (campo.texto.trim() === "") return
        Social.enviar(idAmigo, campo.texto)
        campo.texto = ""
    }
    function estadoDaMensagem(m) {
        if (!m.minha) return ""
        return m.estado === "delivered" ? "Entregue" : m.estado === "sent" ? "Enviada" : "Na fila"
    }

    Mensagem {
        visible: conversa.mensagens.length === 0
        texto: "Nenhuma mensagem ainda. Diga oi!"
    }
    Repeater {
        model: conversa.mensagens
        Item {
            id: balao
            required property var modelData
            width: conversa.width
            height: fundo.height
            Rectangle {
                id: fundo
                x: balao.modelData.minha ? parent.width - width : 0
                width: Math.min(620, Math.max(texto.implicitWidth, rodape.implicitWidth) + 36)
                height: texto.height + rodape.height + 26
                radius: 16
                color: balao.modelData.minha ? Theme.destaque : Theme.cartao
                Text {
                    id: texto
                    x: 18; y: 12
                    width: parent.width - 36
                    text: balao.modelData.texto
                    color: balao.modelData.minha ? Theme.fundo : Theme.texto
                    font.pixelSize: 18
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                }
                Text {
                    id: rodape
                    anchors { right: parent.right; rightMargin: 18; top: texto.bottom; topMargin: 4 }
                    text: Qt.formatDateTime(new Date(balao.modelData.quando), "dd/MM HH:mm")
                          + (balao.modelData.minha ? " · " + conversa.estadoDaMensagem(balao.modelData) : "")
                    color: balao.modelData.minha ? Qt.darker(Theme.fundo, 0.7) : Theme.textoSuave
                    font.pixelSize: 12
                }
            }
        }
    }
    Text {
        visible: conversa.amigo.online === false
        width: parent.width
        text: (conversa.amigo.nome ?? "") + " está offline. As mensagens ficam na fila e são entregues quando ficar online."
        color: Theme.textoSuave
        font.pixelSize: 14
        wrapMode: Text.WordWrap
    }
    Row {
        width: parent.width
        spacing: 16
        CampoTexto {
            id: campo
            objectName: "campoMensagem"
            width: parent.width - enviar.width - 16
            maximo: 2000
            pergunta: "Escreva a mensagem."
            placeholder: "Escreva aqui"
        }
        BotaoDialogo {
            id: enviar
            objectName: "enviarMensagem"
            anchors.bottom: parent.bottom
            width: 160
            principal: true
            texto: "Enviar"
            habilitado: campo.texto.trim() !== ""
            onConfirmado: conversa.enviar()
        }
    }
}
