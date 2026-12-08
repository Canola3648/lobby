// Player de vídeo do visualizador da Galeria (QtMultimedia, backend FFmpeg).
// Fica num arquivo próprio, carregado por Loader: sem o módulo
// qml6-module-qtmultimedia, só o vídeo deixa de tocar e o resto da Galeria segue.
// A = tocar/pausar (no fim, recomeça); esquerda/direita = voltar/avançar 5 s.
import QtQuick
import QtMultimedia
import Lobby.Shell

Item {
    id: player
    objectName: "playerVideo"
    property url source
    // Último quadro (a miniatura da Galeria): fica na tela quando o vídeo acaba.
    property url capa
    // A tela que contém o player está visível (fora dela, pausa).
    property bool ativo: true

    readonly property bool tocando: midia.playbackState === MediaPlayer.PlayingState
    readonly property bool terminou: midia.mediaStatus === MediaPlayer.EndOfMedia
    readonly property real duracao: midia.duration
    readonly property real posicao: midia.position

    function alternar() {
        if (tocando) midia.pause()
        else {
            if (terminou) midia.setPosition(0)
            midia.play()
        }
        mostrarBarra()
    }
    function pular(ms) {
        if (!midia.seekable) return
        midia.setPosition(Math.max(0, Math.min(midia.duration - 100, midia.position + ms)))
        mostrarBarra()
    }
    function mostrarBarra() { barra.opacity = 1; esconderBarra.restart() }

    MediaPlayer {
        id: midia
        source: player.source
        videoOutput: saida
        audioOutput: AudioOutput {}
        onSourceChanged: if (source != "") play()
        onErrorOccurred: (erro, texto) => console.warn("PlayerVideo:", texto)
    }
    onAtivoChanged: if (!ativo) midia.pause()
    Component.onCompleted: { if (source != "") midia.play(); mostrarBarra() }

    VideoOutput {
        id: saida
        anchors.fill: parent
        fillMode: VideoOutput.PreserveAspectFit
    }
    Image {
        anchors.fill: parent
        visible: player.terminou && source != ""
        source: player.capa
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        cache: false
    }
    // Clique (ou toque) no vídeo: tocar/pausar.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        onClicked: player.alternar()
    }

    // Ícone grande no meio quando pausado ou no fim.
    Rectangle {
        anchors.centerIn: parent
        width: 96; height: 96; radius: 48
        color: Qt.rgba(0, 0, 0, 0.55)
        visible: !player.tocando
        Text {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: player.terminou ? 0 : 4
            text: player.terminou ? "↻" : "▶"
            color: "white"
            font.pixelSize: 44
        }
    }

    function tempo(ms) {
        const s = Math.max(0, Math.floor(ms / 1000))
        return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
    }

    // Barra de tempo: aparece ao mexer e some 3 s depois enquanto toca.
    Item {
        id: barra
        objectName: "barraVideo"
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 76 }
        height: 40
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Timer { id: esconderBarra; interval: 3000; onTriggered: if (player.tocando) barra.opacity = 0 }
        Connections { target: player; function onTocandoChanged() { player.mostrarBarra() } }

        Text {
            id: textoPosicao
            objectName: "tempoVideo"
            x: 32; anchors.verticalCenter: parent.verticalCenter
            text: player.tempo(player.posicao)
            color: "white"
            font.pixelSize: 15
        }
        Text {
            id: textoDuracao
            anchors { right: parent.right; rightMargin: 32; verticalCenter: parent.verticalCenter }
            text: player.tempo(player.duracao)
            color: "#D7D7DD"
            font.pixelSize: 15
        }
        Item {
            id: trilho
            anchors { left: textoPosicao.right; right: textoDuracao.left; leftMargin: 16; rightMargin: 16; verticalCenter: parent.verticalCenter }
            height: 24
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width; height: 4; radius: 2
                color: Qt.rgba(1, 1, 1, 0.3)
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: player.duracao > 0 ? parent.width * player.posicao / player.duracao : 0
                height: 4; radius: 2
                color: Theme.destaque
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                x: (player.duracao > 0 ? parent.width * player.posicao / player.duracao : 0) - width / 2
                width: 14; height: 14; radius: 7
                color: "white"
            }
            // Clicar ou arrastar na barra (mouse ou toque) vai para o ponto.
            MouseArea {
                anchors.fill: parent
                anchors.margins: -8
                function ir(x) {
                    if (player.duracao > 0 && midia.seekable)
                        midia.setPosition(Math.max(0, Math.min(1, (x - 8) / trilho.width)) * player.duracao)
                    player.mostrarBarra()
                }
                onPressed: (e) => ir(e.x)
                onPositionChanged: (e) => { if (pressed) ir(e.x) }
            }
        }
    }
}
