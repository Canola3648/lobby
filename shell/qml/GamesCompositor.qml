// Compositor for games and apps. The shell runs inside cage and is itself a
// nested Wayland compositor: games are its clients and show in the "layer" (an
// Item of the main window, below the stage). This way Home and the quick menu
// are drawn on top of the game, without closing the game. Only created outside
// the tests (Execution.compositorAvailable).
import QtQuick
import QtQml
import QtWayland.Compositor
import QtWayland.Compositor.XdgShell
import Lobby.Shell

WaylandCompositor {
    id: compositor
    socketName: "wayland-lblaunch"

    required property Window win
    required property Item layerItem
    // Surface in front: the most recent one with the game's own window. The
    // Xwayland screen (black, full screen) only shows when there is no other:
    // games that only speak X11. Some Wayland games still open X11 for an
    // instant (e.g. GLEW) and cannot stay hidden behind it.
    readonly property int currentSurfaceIndex: {
        for (let i = surfaces.length - 1; i >= 0; --i)
            if (!Execution.isXwayland(surfaces[i].surface.client.processId)) return i
        return surfaces.length - 1
    }
    readonly property var currentSurface: currentSurfaceIndex >= 0 ? surfaces[currentSurfaceIndex] : null
    property var surfaces: []
    signal newSurface()

    Component.onCompleted: Execution.socketWayland = socketName

    WaylandOutput {
        id: output
        sizeFollowsWindow: true
        window: compositor.win
    }

    // With the game in front, the keyboard goes to it.
    function focusGame() {
        const item = gameItems.objectAt(currentSurfaceIndex)
        if (item) { item.forceActiveFocus(); item.takeFocus() }
    }

    // Games stay inside the mouse tracker, so the cursor the game asks for
    // (arrow, hand, text or none) is drawn where the mouse is. The system
    // cursor is blank in the game (Input) and this one hides after 5 s without
    // moving, as in the rest of the shell.
    WaylandMouseTracker {
        id: tracker
        parent: compositor.layerItem
        anchors.fill: parent
        windowSystemCursorEnabled: true
        WaylandCursorItem {
            seat: compositor.defaultSeat
            x: tracker.mouseX
            y: tracker.mouseY
            z: 100
            visible: surface !== null && tracker.containsMouse && Input.showCursor
        }
    }

    // Instantiator (not Repeater): the compositor is not an Item. Each
    // ShellSurfaceItem goes into the window layer.
    Instantiator {
        id: gameItems
        model: compositor.surfaces
        delegate: ShellSurfaceItem {
            required property var modelData
            required property int index
            parent: tracker
            shellSurface: modelData
            // The game may draw smaller than the screen (e.g. 1280×720 on a
            // Full HD monitor): the surface is scaled up, centered and
            // undistorted, instead of sitting in a corner with borders. Input
            // is converted by the item itself (local coordinates do not change
            // with the scale).
            readonly property real fitScale: width > 0 && height > 0
                ? Math.min(tracker.width / width, tracker.height / height) : 1
            transformOrigin: Item.TopLeft
            scale: fitScale
            x: Math.round((tracker.width - width * fitScale) / 2)
            y: Math.round((tracker.height - height * fitScale) / 2)
            smooth: true
            autoCreatePopupItems: true
            // Only the top one shows; the others (old dialogs) stay hidden.
            visible: compositor !== null && index === compositor.currentSurfaceIndex
            Component.onCompleted: {
                if (modelData.toplevel)
                    modelData.toplevel.sendFullscreen(Qt.size(compositor.win.width, compositor.win.height))
            }
        }
    }

    // If the window changes size (monitor change), the game follows.
    Connections {
        target: compositor.win
        function onWidthChanged() { compositor.resendSize() }
        function onHeightChanged() { compositor.resendSize() }
    }
    function resendSize() {
        for (const s of surfaces)
            if (s.toplevel) s.toplevel.sendFullscreen(Qt.size(win.width, win.height))
    }

    // Viewporter (backends/viewporter.h): SDL games that change resolution in full screen ask
    // for the surface to be shown at the screen size (scaling in the compositor).
    Viewporter {}

    // Asks clients not to draw their own frame (the game takes the screen).
    XdgDecorationManagerV1 { preferredMode: XdgToplevel.ServerSideDecoration }

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            compositor.surfaces = compositor.surfaces.concat([xdgSurface])
            // Removed from the list here (and not in the item, which may already be
            // destroyed).
            xdgSurface.surface.surfaceDestroyed.connect(() => {
                compositor.surfaces = compositor.surfaces.filter(s => s !== xdgSurface)
            })
            compositor.newSurface()
        }
    }
}
