// Compositor dos jogos e apps. O shell roda dentro do cage e é, ele mesmo,
// um compositor Wayland aninhado: os jogos são clientes dele e aparecem na
// "camada" (um Item da janela principal, por baixo do palco). Assim a Home
// e o menu rápido são desenhados por cima do jogo, sem fechar o jogo.
// Criado só fora dos testes (Execucao.compositorDisponivel).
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
    // Superfície que está na frente: a mais recente com janela própria do
    // jogo. A tela do Xwayland (preta, em tela cheia) só aparece quando não
    // há outra: jogos que só falam X11. Alguns jogos Wayland ainda abrem o
    // X11 por um instante (ex.: GLEW) e não podem ficar escondidos atrás dele.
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

    // Com o jogo na frente, o teclado vai para ele.
    function focusGame() {
        const item = gameItems.objectAt(currentSurfaceIndex)
        if (item) { item.forceActiveFocus(); item.takeFocus() }
    }

    // Os jogos ficam dentro do rastreador do mouse, para o cursor que o jogo
    // pede (seta, mãozinha, texto ou nenhum) ser desenhado onde está o mouse.
    // O cursor do sistema fica em branco no jogo (Entrada) e este some depois
    // de 5 s parado, como no resto do shell.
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

    // Instantiator (e não Repeater): o compositor não é um Item. Cada
    // ShellSurfaceItem vai para a camada da janela.
    Instantiator {
        id: gameItems
        model: compositor.surfaces
        delegate: ShellSurfaceItem {
            required property var modelData
            required property int index
            parent: tracker
            shellSurface: modelData
            // O jogo pode desenhar menor que a tela (ex.: 1280×720 num monitor
            // Full HD): a superfície é ampliada, centrada e sem distorcer, em
            // vez de ficar num canto com bordas. A entrada é convertida pelo
            // próprio item (as coordenadas locais não mudam com a escala).
            readonly property real fitScale: width > 0 && height > 0
                ? Math.min(tracker.width / width, tracker.height / height) : 1
            transformOrigin: Item.TopLeft
            scale: fitScale
            x: Math.round((tracker.width - width * fitScale) / 2)
            y: Math.round((tracker.height - height * fitScale) / 2)
            smooth: true
            autoCreatePopupItems: true
            // Só a de cima aparece; as outras (diálogos antigos) ficam escondidas.
            visible: compositor !== null && index === compositor.currentSurfaceIndex
            Component.onCompleted: {
                if (modelData.toplevel)
                    modelData.toplevel.sendFullscreen(Qt.size(compositor.win.width, compositor.win.height))
            }
        }
    }

    // Se a janela mudar de tamanho (troca de monitor), o jogo acompanha.
    Connections {
        target: compositor.win
        function onWidthChanged() { compositor.resendSize() }
        function onHeightChanged() { compositor.resendSize() }
    }
    function resendSize() {
        for (const s of surfaces)
            if (s.toplevel) s.toplevel.sendFullscreen(Qt.size(win.width, win.height))
    }

    // Viewporter (backends/viewporter.h): jogos SDL que trocam de resolução em tela cheia pedem
    // para a superfície ser mostrada no tamanho da tela (escala no compositor).
    Viewporter {}

    // Pede aos clientes que não desenhem moldura própria (o jogo ocupa a tela).
    XdgDecorationManagerV1 { preferredMode: XdgToplevel.ServerSideDecoration }

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            compositor.surfaces = compositor.surfaces.concat([xdgSurface])
            // Tirada da lista aqui (e não no item, que já pode ter sido destruído).
            xdgSurface.surface.surfaceDestroyed.connect(() => {
                compositor.surfaces = compositor.surfaces.filter(s => s !== xdgSurface)
            })
            compositor.newSurface()
        }
    }
}
