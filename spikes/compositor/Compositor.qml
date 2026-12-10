// Minimal compositor: clients (games) in full screen and, on top, a "Home"
// layer that shows with Super or F12 without closing the client.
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
            color: "black"  // no client: black, to tell it apart from the app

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

            // Home layer, drawn by the shell itself on top of the game.
            Rectangle {
                id: home
                anchors.fill: parent
                color: Qt.rgba(0.14, 0.14, 0.15, 0.80)  // translucent: the game shows behind it
                visible: compositor.homeVisible
                Text {
                    anchors.centerIn: parent
                    color: "#EDEDF0"
                    font.pixelSize: 36
                    text: "Home (spike)\n" + compositor.surfaces.length + " client(s) open\nSuper/F12 switches · Ctrl+Alt+Backspace closes the spike"
                    horizontalAlignment: Text.AlignHCenter
                }
                Rectangle {
                    anchors { fill: parent; margins: 8 }
                    color: "transparent"; border.color: "#58D8A4"; border.width: 4
                }
            }

            // The compositor gets the keyboard before the clients.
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

    // Screenshot script: client alone, then with Home on top.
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

    // xdg surfaces of the open clients.
    property var surfaces: []

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            compositor.surfaces = compositor.surfaces.concat([xdgSurface])
            compositor.homeVisible = false
        }
    }
}
