// Conversas: os amigos com mensagens, as não lidas primeiro. A abre a conversa.
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property bool aberto: Social.estado !== "semServico" && Social.estado !== "trancado"
    property string idAberto: ""
    readonly property var lista: Social.amigos.slice().sort((a, b) => b.naoLidas - a.naoLidas)

    SemOnline { visible: !secao.aberto }
    Mensagem {
        visible: secao.aberto && Social.amigos.length === 0
        texto: "As conversas com os seus amigos aparecem aqui."
    }
    Repeater {
        model: secao.aberto ? secao.lista : []
        LinhaAmigo {
            required property var modelData
            objectName: "conversa_" + modelData.nome
            amigo: modelData
            detalhe: modelData.naoLidas > 0 ? (modelData.naoLidas === 1 ? "1 mensagem nova" : modelData.naoLidas + " mensagens novas")
                     : modelData.naFila > 0 ? "Esperando " + modelData.nome + " ficar online"
                     : (modelData.online ? "Online" : "Offline")
            onConfirmado: { secao.idAberto = modelData.id; secao.tela.abrirSubtela(modelData.nome, conversa) }
        }
    }
    Component { id: conversa; Conversa { tela: secao.tela; idAmigo: secao.idAberto } }
}
