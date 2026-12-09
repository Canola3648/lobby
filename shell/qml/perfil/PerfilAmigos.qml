// Lista de amigos do Serviço online (TermChat): online primeiro. A abre a
// conversa; + pergunta se quer remover o amigo.
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property bool aberto: Social.estado !== "semServico" && Social.estado !== "trancado"
    property string idAberto: ""

    SemOnline { visible: !secao.aberto }
    Mensagem {
        visible: secao.aberto && Social.amigos.length === 0
        texto: "Envie solicitações de amizade aos usuários com quem quer jogar online! Em \"Adicionar amigo\" estão o seu ID e o jeito de adicionar o de outra pessoa."
    }
    Repeater {
        model: secao.aberto ? Social.amigos : []
        LinhaAmigo {
            id: linha
            required property var modelData
            objectName: "amigo_" + modelData.nome
            amigo: modelData
            onConfirmado: { secao.idAberto = modelData.id; secao.tela.abrirSubtela(modelData.nome, conversa) }
            Connections {
                target: Entrada
                enabled: linha.selecionado && !secao.tela.camadaAberta && !Entrada.cartaoAberto
                function onAcionada(acao) {
                    if (acao !== Entrada.Mais) return
                    const a = linha.amigo
                    secao.tela.confirmar("Remover " + a.nome + " da lista de amigos?\nVocês deixam de se ver online e a conversa é apagada.",
                                         "Remover", () => Social.remover(a.id))
                }
            }
        }
    }
    Component { id: conversa; Conversa { tela: secao.tela; idAmigo: secao.idAberto } }
}
