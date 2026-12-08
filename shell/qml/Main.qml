// Janela principal do shell. O conteúdo é desenhado em 1280×720 (resolução
// do mockup) e escalado para a tela, mantendo a proporção.
import QtQuick
import QtQuick.Window

Window {
    id: janela
    objectName: "janelaPrincipal"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia
    visible: true
    title: "Aspis"
    color: Theme.fundo

    // Saída de emergência durante o desenvolvimento.
    Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }

    Item {
        id: palco
        width: Theme.larguraReferencia
        height: Theme.alturaReferencia
        anchors.centerIn: parent
        scale: Math.min(janela.width / width, janela.height / height)

        TelaTeste { anchors.fill: parent }
    }
}
