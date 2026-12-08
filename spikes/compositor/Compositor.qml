// Compositor mínimo: clientes (jogos) em tela cheia e, por cima, uma
// camada "Home" que aparece com Super ou F12 sem fechar o cliente.
import QtQuick
import QtWayland.Compositor
import QtWayland.Compositor.XdgShell

WaylandCompositor {
    id: compositor
    socketName: "wayland-lblaunch"

    property bool homeVisivel: true
    property string pastaCaptura: ""

    WaylandOutput {
        id: saida
        sizeFollowsWindow: true
        window: Window {
            id: janela
            width: 1280
            height: 720
            visible: true
            color: "black"  // sem cliente: preto, para diferenciar do app

            // Camada dos jogos/apps.
            Item {
                id: camadaClientes
                anchors.fill: parent
                Repeater {
                    model: compositor.superficies
                    ShellSurfaceItem {
                        required property var modelData
                        shellSurface: modelData
                        anchors.fill: parent
                        autoCreatePopupItems: true
                        onSurfaceDestroyed: compositor.superficies = compositor.superficies.filter(s => s !== modelData)
                        Component.onCompleted: modelData.toplevel.sendFullscreen(Qt.size(janela.width, janela.height))
                    }
                }
            }

            // Camada Home, desenhada pelo próprio shell por cima do jogo.
            Rectangle {
                id: home
                anchors.fill: parent
                color: Qt.rgba(0.14, 0.14, 0.15, 0.80)  // translúcida: o jogo aparece por trás
                visible: compositor.homeVisivel
                Text {
                    anchors.centerIn: parent
                    color: "#EDEDF0"
                    font.pixelSize: 36
                    text: "Home (spike)\n" + compositor.superficies.length + " cliente(s) aberto(s)\nSuper/F12 alterna · Ctrl+Alt+Backspace fecha o spike"
                    horizontalAlignment: Text.AlignHCenter
                }
                Rectangle {
                    anchors { fill: parent; margins: 8 }
                    color: "transparent"; border.color: "#58D8A4"; border.width: 4
                }
            }

            // O compositor recebe o teclado antes dos clientes.
            Shortcut { sequences: ["Meta+H", "F12"]; context: Qt.ApplicationShortcut; onActivated: compositor.homeVisivel = !compositor.homeVisivel }
            Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
            Item {
                focus: compositor.homeVisivel
                Keys.onPressed: (e) => {
                    if (e.key === Qt.Key_Super_L || e.key === Qt.Key_Meta) compositor.homeVisivel = !compositor.homeVisivel
                }
            }
        }
    }

    // Roteiro de captura: cliente sozinho, depois com a Home por cima.
    Timer {
        id: roteiro
        property int passo: 0
        interval: 2500
        repeat: true
        running: compositor.pastaCaptura !== "" && compositor.superficies.length > 0
        onTriggered: {
            const nome = compositor.pastaCaptura + "/passo" + passo + (compositor.homeVisivel ? "-home" : "-cliente") + ".png"
            janela.contentItem.grabToImage(r => {
                r.saveToFile(nome); console.log("captura:", nome)
                compositor.homeVisivel = !compositor.homeVisivel
            })
            if (++passo >= 3) { stop(); Qt.callLater(Qt.quit) }
        }
    }

    // Superfícies xdg dos clientes abertos.
    property var superficies: []

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            compositor.superficies = compositor.superficies.concat([xdgSurface])
            compositor.homeVisivel = false
        }
    }
}
