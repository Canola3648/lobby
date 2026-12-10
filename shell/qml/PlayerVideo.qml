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
    property url cover
    // A tela que contém o player está visível (fora dela, pausa).
    property bool isActive: true

    readonly property bool playing: media.playbackState === MediaPlayer.PlayingState
    readonly property bool ended: media.mediaStatus === MediaPlayer.EndOfMedia
    readonly property real totalDuration: media.duration
    readonly property real position: media.position

    function toggle() {
        if (playing) media.pause()
        else {
            if (ended) media.setPosition(0)
            media.play()
        }
        showBar()
    }
    function skip(ms) {
        if (!media.seekable) return
        media.setPosition(Math.max(0, Math.min(media.duration - 100, media.position + ms)))
        showBar()
    }
    function showBar() { barColor.opacity = 1; hideBar.restart() }

    MediaPlayer {
        id: media
        source: player.source
        videoOutput: output
        audioOutput: AudioOutput {}
        onSourceChanged: if (source != "") play()
        onErrorOccurred: (error, caption) => console.warn("PlayerVideo:", caption)
    }
    onIsActiveChanged: if (!isActive) media.pause()
    Component.onCompleted: { if (source != "") media.play(); showBar() }

    VideoOutput {
        id: output
        anchors.fill: parent
        fillMode: VideoOutput.PreserveAspectFit
    }
    Image {
        anchors.fill: parent
        visible: player.ended && source != ""
        source: player.cover
        fillMode: Image.PreserveAspectFit
        asynchronous: true
        cache: false
    }
    // Clique (ou toque) no vídeo: tocar/pausar.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        onClicked: player.toggle()
    }

    // Ícone grande no meio quando pausado ou no fim.
    Rectangle {
        anchors.centerIn: parent
        width: 96; height: 96; radius: 48
        color: Qt.rgba(0, 0, 0, 0.55)
        visible: !player.playing
        Text {
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: player.ended ? 0 : 4
            text: player.ended ? "↻" : "▶"
            color: "white"
            font.pixelSize: 44
        }
    }

    function formatTime(ms) {
        const s = Math.max(0, Math.floor(ms / 1000))
        return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0")
    }

    // Barra de tempo: aparece ao mexer e some 3 s depois enquanto toca.
    Item {
        id: barColor
        objectName: "videoBar"
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; bottomMargin: 76 }
        height: 40
        Behavior on opacity { NumberAnimation { duration: 200 } }
        Timer { id: hideBar; interval: 3000; onTriggered: if (player.playing) barColor.opacity = 0 }
        Connections { target: player; function onPlayingChanged() { player.showBar() } }

        Text {
            id: positionText
            objectName: "videoTime"
            x: 32; anchors.verticalCenter: parent.verticalCenter
            text: player.formatTime(player.position)
            color: "white"
            font.pixelSize: 15
        }
        Text {
            id: durationText
            anchors { right: parent.right; rightMargin: 32; verticalCenter: parent.verticalCenter }
            text: player.formatTime(player.totalDuration)
            color: "#D7D7DD"
            font.pixelSize: 15
        }
        Item {
            id: track
            anchors { left: positionText.right; right: durationText.left; leftMargin: 16; rightMargin: 16; verticalCenter: parent.verticalCenter }
            height: 24
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width; height: 4; radius: 2
                color: Qt.rgba(1, 1, 1, 0.3)
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: player.totalDuration > 0 ? parent.width * player.position / player.totalDuration : 0
                height: 4; radius: 2
                color: Theme.accent
            }
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                x: (player.totalDuration > 0 ? parent.width * player.position / player.totalDuration : 0) - width / 2
                width: 14; height: 14; radius: 7
                color: "white"
            }
            // Clicar ou arrastar na barra (mouse ou toque) vai para o ponto.
            MouseArea {
                anchors.fill: parent
                anchors.margins: -8
                function seekTo(x) {
                    if (player.totalDuration > 0 && media.seekable)
                        media.setPosition(Math.max(0, Math.min(1, (x - 8) / track.width)) * player.totalDuration)
                    player.showBar()
                }
                onPressed: (e) => seekTo(e.x)
                onPositionChanged: (e) => { if (pressed) seekTo(e.x) }
            }
        }
    }
}
