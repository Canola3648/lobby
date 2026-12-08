// Tela provisória para atalhos que ainda não existem (fases 4 a 6).
import QtQuick
import Lobby.Shell

Item {
    id: tela
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    property string titulo: ""
    signal voltar()

    Component.onCompleted: MotorFoco.escopo = tela

    Connections {
        target: Entrada
        function onAcionada(acao) { if (acao === Entrada.Voltar) tela.voltar() }
    }

    Text {
        x: 48; y: 0; height: 76
        verticalAlignment: Text.AlignVCenter
        text: tela.titulo
        color: Theme.texto
        font.pixelSize: 22
    }
    Rectangle { x: 28; y: 76; width: parent.width - 56; height: 1; color: Theme.linha }
    Text {
        anchors.centerIn: parent
        text: "Esta tela chega numa próxima fase."
        color: Theme.textoSecundario
        font.pixelSize: 20
    }
    Rodape { dicas: [{ botao: "B", texto: "Voltar" }] }
}
