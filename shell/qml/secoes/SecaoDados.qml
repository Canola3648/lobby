import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    Component.onCompleted: Armazenamento.atualizar()

    // Barras de espaço dos discos (mockup: duas barras lado a lado).
    Item {
        width: parent.width; height: 96
        Row {
            x: 16; y: 4; width: parent.width - 32
            spacing: 40
            Repeater {
                model: Armazenamento.discos
                Column {
                    id: disco
                    required property var modelData
                    objectName: "disco"
                    width: (parent.width - 40) / 2
                    spacing: 8
                    Text { text: disco.modelData.nome; color: Theme.texto; font.pixelSize: 15 }
                    Rectangle {
                        width: parent.width; height: 8
                        color: "transparent"
                        border { color: Theme.textoSuave; width: 1 }
                        Rectangle { width: parent.width * disco.modelData.ocupado; height: parent.height; color: Theme.textoSuave }
                    }
                    Item {
                        width: parent.width; height: 24
                        Text { anchors.bottom: parent.bottom; text: "Espaço disponível"; color: Theme.textoSuave; font.pixelSize: 12 }
                        Text { anchors { right: parent.right; bottom: parent.bottom } text: disco.modelData.livre; color: Theme.texto; font.pixelSize: 19 }
                    }
                }
            }
        }
    }
    TituloGrupo { texto: "Capturas, vídeos e downloads" }
    LinhaSimNao {
        objectName: "linha_gravarVideo"
        visible: Gravacao.disponivel
        rotulo: "Gravar os últimos 30 segundos"
        chave: "captura/gravarVideo"
        nota: "Com um software aberto, segure o botão de captura para salvar em Vídeos os últimos 30 segundos. Usa um pouco da GPU (ou do processador) enquanto o software está aberto."
    }
    Repeater {
        model: Armazenamento.pastas
        LinhaConfiguracao {
            required property var modelData
            rotulo: modelData.nome
            valor: modelData.tamanho
            nota: modelData.caminho
            onConfirmado: Armazenamento.atualizar()
        }
    }
}
