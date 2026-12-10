// Compositor mínimo: clientes (jogos) em tela cheia e, por cima, uma
// camada "Home" que aparece com Super ou F12 sem fechar o cliente.
import QtQuick
import QtWayland.Compositor
import QtWayland.Compositor.XdgShell

WaylandCompositor {
    id: compositor
    socketName: "wayland-lblaunch"

    property bool homeVisible: true
    property string captureFolder: ""

    WaylandOutput {
        id: output
        sizeFollowsWindow: true
        window: Window {
            id: win
            width: 1280
            height: 720
            visible: true
            color: "black"  // sem cliente: preto, para diferenciar do app

            // Camada dos jogos/apps.
            Item {
                id: clientsLayer
                anchors.fill: parent
                Repeater {
                    model: compositor.surfaces
                    ShellSurfaceItem {
                        required property var modelData
                        shellSurface: modelData
                        anchors.fill: parent
                        autoCreatePopupItems: true
                        onSurfaceDestroyed: compositor.surfaces = compositor.surfaces.filter(s => s !== modelData)
                        Component.onCompleted: modelData.toplevel.sendFullscreen(Qt.size(win.width, win.height))
                    }
                }
            }

            // Camada Home, desenhada pelo próprio shell por cima do jogo.
            Rectangle {
                id: home
                anchors.fill: parent
                color: Qt.rgba(0.14, 0.14, 0.15, 0.80)  // translúcida: o jogo aparece por trás
                visible: compositor.homeVisible
                Text {
                    anchors.centerIn: parent
                    color: "#EDEDF0"
                    font.pixelSize: 36
                    text: "Home (spike)\n" + compositor.surfaces.length + " cliente(s) aberto(s)\nSuper/F12 alterna · Ctrl+Alt+Backspace fecha o spike"
                    horizontalAlignment: Text.AlignHCenter
                }
                Rectangle {
                    anchors { fill: parent; margins: 8 }
                    color: "transparent"; border.color: "#58D8A4"; border.width: 4
                }
            }

            // O compositor recebe o teclado antes dos clientes.
            Shortcut { sequences: ["Meta+H", "F12"]; context: Qt.ApplicationShortcut; onActivated: compositor.homeVisible = !compositor.homeVisible }
            Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
            Item {
                focus: compositor.homeVisible
                Keys.onPressed: (e) => {
                    if (e.key === Qt.Key_Super_L || e.key === Qt.Key_Meta) compositor.homeVisible = !compositor.homeVisible
                }
            }
        }
    }

    // Roteiro de captura: cliente sozinho, depois com a Home por cima.
    Timer {
        id: script
        property int step: 0
        interval: 2500
        repeat: true
        running: compositor.captureFolder !== "" && compositor.surfaces.length > 0
        onTriggered: {
            const name = compositor.captureFolder + "/passo" + step + (compositor.homeVisible ? "-home" : "-cliente") + ".png"
            win.contentItem.grabToImage(r => {
                r.saveToFile(name); console.log("capture:", name)
                compositor.homeVisible = !compositor.homeVisible
            })
            if (++step >= 3) { stop(); Qt.callLater(Qt.quit) }
        }
    }

    // Superfícies xdg dos clientes abertos.
    property var surfaces: []

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            compositor.surfaces = compositor.surfaces.concat([xdgSurface])
            compositor.homeVisible = false
        }
    }
}
