// Glifo de botão (A, B, X, Y, +...) no formato do dispositivo em uso.
import QtQuick
import Aspis.Shell

Rectangle {
    id: glifo
    // Chave abstrata do mockup: A (confirmar), B (voltar), X, Y, +, L, R.
    property string botao: "A"
    property int tamanho: 22
    property color corTexto: Theme.fundo
    readonly property string texto: Entrada.glifos[botao] ?? botao
    readonly property bool largo: texto.length > 1

    height: tamanho
    radius: tamanho / 2
    width: Math.max(tamanho, rotulo.implicitWidth + (largo ? tamanho * 0.64 : 0))
    color: Theme.texto

    Text {
        id: rotulo
        anchors.centerIn: parent
        text: glifo.texto
        color: glifo.corTexto
        font { pixelSize: Math.round(glifo.tamanho * (glifo.largo ? 0.5 : 0.58)); weight: Font.Bold }
    }
}
