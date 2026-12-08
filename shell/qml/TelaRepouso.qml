// Modo repouso: monitor desligado (DPMS) e tela preta. Só o botão Home
// acorda (no teclado, a tecla Super, que é o Home dele). Ao acordar, vai
// para a tela de bloqueio.
import QtQuick
import Lobby.Shell

Rectangle {
    id: tela
    objectName: "telaRepouso"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia
    color: "black"

    signal acordar()

    Component.onCompleted: MotorFoco.escopo = tela
    // Espera o quadro preto chegar à tela (no primeiro quadro o Qt ainda
    // configura o modo do monitor, o que o religaria).
    Timer { interval: 400; running: true; onTriggered: Tela.desligar() }
    Component.onDestruction: Tela.ligar()

    Connections {
        target: Entrada
        function onAcionada(acao) { if (acao === Entrada.Home) tela.acordar() }
    }
}
