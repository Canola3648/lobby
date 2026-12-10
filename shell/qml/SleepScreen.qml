// Modo repouso: monitor desligado (DPMS) e tela preta. Só o botão Home
// acorda (no teclado, a tecla Super, que é o Home dele). Ao acordar, vai
// para a tela de bloqueio.
import QtQuick
import Lobby.Shell

Rectangle {
    id: view
    objectName: "sleepScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight
    color: "black"

    signal wake()

    Component.onCompleted: FocusEngine.scope = view
    // Espera o quadro preto chegar à tela (no primeiro quadro o Qt ainda
    // configura o modo do monitor, o que o religaria).
    Timer { interval: 400; running: true; onTriggered: DisplayPower.powerOff() }
    Component.onDestruction: DisplayPower.turnOn()

    Connections {
        target: Input
        function onActionFired(action) { if (action === Input.Home) view.wake() }
    }
}
