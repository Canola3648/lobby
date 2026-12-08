// Rodapé padrão: silhueta do dispositivo em uso à esquerda e dicas de botão
// à direita. Os glifos trocam sozinhos com o dispositivo (controle tem prioridade).
import QtQuick
import Aspis.Shell

Item {
    id: rodape
    // Lista de dicas: [{ botao: "A", texto: "Confirmar" }, ...]. Chaves: A, B, X, Y, +, L, R.
    property var dicas: []

    height: 64
    anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 28; rightMargin: 28 }

    readonly property var acaoDaChave: ({
        "A": Entrada.Confirmar, "B": Entrada.Voltar, "X": Entrada.AcaoX,
        "Y": Entrada.AcaoY, "+": Entrada.Mais, "L": Entrada.L, "R": Entrada.R
    })

    Rectangle { anchors { left: parent.left; right: parent.right; top: parent.top } height: 1; color: Theme.linha }

    Image {
        id: silhueta
        objectName: "silhueta"
        anchors { left: parent.left; verticalCenter: parent.verticalCenter }
        width: 56; height: 32
        sourceSize: Qt.size(112, 64)
        // Genérico usa o desenho do Xbox.
        readonly property string arquivo: Entrada.nomeDispositivo === "generico" ? "xbox" : Entrada.nomeDispositivo
        source: "qrc:/aspis/dispositivos/" + arquivo + ".svg"
    }

    Row {
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        spacing: 24
        Repeater {
            model: rodape.dicas
            delegate: Item {
                id: dica
                required property var modelData
                readonly property string glifo: Entrada.glifos[modelData.botao] ?? modelData.botao
                objectName: "dica_" + modelData.botao
                width: linha.width; height: 34
                Row {
                    id: linha
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Rectangle {
                        objectName: "glifo"
                        readonly property bool largo: dica.glifo.length > 1
                        anchors.verticalCenter: parent.verticalCenter
                        height: 22; radius: 11
                        width: Math.max(22, textoGlifo.implicitWidth + (largo ? 14 : 0))
                        color: Theme.texto
                        Text {
                            id: textoGlifo
                            anchors.centerIn: parent
                            text: dica.glifo
                            color: Theme.fundo
                            font { pixelSize: parent.largo ? 11 : 13; weight: Font.Bold }
                        }
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: dica.modelData.texto
                        color: Theme.texto
                        font.pixelSize: 16
                    }
                }
                // Clicar na dica faz a mesma ação do botão.
                MouseArea {
                    anchors.fill: parent
                    onClicked: Entrada.acionar(rodape.acaoDaChave[dica.modelData.botao])
                }
            }
        }
    }
}
