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

    required property Window janela
    required property Item camada
    // Superfície que está na frente: a mais recente com janela própria do
    // jogo. A tela do Xwayland (preta, em tela cheia) só aparece quando não
    // há outra: jogos que só falam X11. Alguns jogos Wayland ainda abrem o
    // X11 por um instante (ex.: GLEW) e não podem ficar escondidos atrás dele.
    readonly property int indiceAtual: {
        for (let i = superficies.length - 1; i >= 0; --i)
            if (!Execucao.ehXwayland(superficies[i].surface.client.processId)) return i
        return superficies.length - 1
    }
    readonly property var superficieAtual: indiceAtual >= 0 ? superficies[indiceAtual] : null
    property var superficies: []
    signal superficieNova()

    Component.onCompleted: Execucao.socketWayland = socketName

    WaylandOutput {
        id: saida
        sizeFollowsWindow: true
        window: compositor.janela
    }

    // Com o jogo na frente, o teclado vai para ele.
    function focarJogo() {
        const item = itensJogo.objectAt(indiceAtual)
        if (item) { item.forceActiveFocus(); item.takeFocus() }
    }

    // Os jogos ficam dentro do rastreador do mouse, para o cursor que o jogo
    // pede (seta, mãozinha, texto ou nenhum) ser desenhado onde está o mouse.
    // O cursor do sistema fica em branco no jogo (Entrada) e este some depois
    // de 5 s parado, como no resto do shell.
    WaylandMouseTracker {
        id: rastreador
        parent: compositor.camada
        anchors.fill: parent
        windowSystemCursorEnabled: true
        WaylandCursorItem {
            seat: compositor.defaultSeat
            x: rastreador.mouseX
            y: rastreador.mouseY
            z: 100
            visible: surface !== null && rastreador.containsMouse && Entrada.cursorVisivel
        }
    }

    // Instantiator (e não Repeater): o compositor não é um Item. Cada
    // ShellSurfaceItem vai para a camada da janela.
    Instantiator {
        id: itensJogo
        model: compositor.superficies
        delegate: ShellSurfaceItem {
            required property var modelData
            required property int index
            parent: rastreador
            shellSurface: modelData
            // O jogo pode desenhar menor que a tela (ex.: 1280×720 num monitor
            // Full HD): a superfície é ampliada, centrada e sem distorcer, em
            // vez de ficar num canto com bordas. A entrada é convertida pelo
            // próprio item (as coordenadas locais não mudam com a escala).
            readonly property real escala: width > 0 && height > 0
                ? Math.min(rastreador.width / width, rastreador.height / height) : 1
            transformOrigin: Item.TopLeft
            scale: escala
            x: Math.round((rastreador.width - width * escala) / 2)
            y: Math.round((rastreador.height - height * escala) / 2)
            smooth: true
            autoCreatePopupItems: true
            // Só a de cima aparece; as outras (diálogos antigos) ficam escondidas.
            visible: compositor !== null && index === compositor.indiceAtual
            Component.onCompleted: {
                if (modelData.toplevel)
                    modelData.toplevel.sendFullscreen(Qt.size(compositor.janela.width, compositor.janela.height))
            }
        }
    }

    // Se a janela mudar de tamanho (troca de monitor), o jogo acompanha.
    Connections {
        target: compositor.janela
        function onWidthChanged() { compositor.reenviarTamanho() }
        function onHeightChanged() { compositor.reenviarTamanho() }
    }
    function reenviarTamanho() {
        for (const s of superficies)
            if (s.toplevel) s.toplevel.sendFullscreen(Qt.size(janela.width, janela.height))
    }

    // Viewporter (backends/viewporter.h): jogos SDL que trocam de resolução em tela cheia pedem
    // para a superfície ser mostrada no tamanho da tela (escala no compositor).
    Viewporter {}

    // Pede aos clientes que não desenhem moldura própria (o jogo ocupa a tela).
    XdgDecorationManagerV1 { preferredMode: XdgToplevel.ServerSideDecoration }

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            compositor.superficies = compositor.superficies.concat([xdgSurface])
            // Tirada da lista aqui (e não no item, que já pode ter sido destruído).
            xdgSurface.surface.surfaceDestroyed.connect(() => {
                compositor.superficies = compositor.superficies.filter(s => s !== xdgSurface)
            })
            compositor.superficieNova()
        }
    }
}
