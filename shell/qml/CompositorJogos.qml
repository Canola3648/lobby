// Compositor dos jogos e apps. O shell roda dentro do cage e é, ele mesmo,
// um compositor Wayland aninhado: os jogos são clientes dele e aparecem na
// "camada" (um Item da janela principal, por baixo do palco). Assim a Home
// e o menu rápido são desenhados por cima do jogo, sem fechar o jogo.
// Criado só fora dos testes (Execucao.compositorDisponivel).
import QtQuick
import QtQml
import QtWayland.Compositor
import QtWayland.Compositor.XdgShell
import Aspis.Shell

WaylandCompositor {
    id: compositor
    socketName: "wayland-aspis"

    required property Window janela
    required property Item camada
    // Superfície que está na frente (a mais recente do jogo).
    readonly property var superficieAtual: superficies.length > 0 ? superficies[superficies.length - 1] : null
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
        const item = itensJogo.objectAt(superficies.length - 1)
        if (item) { item.forceActiveFocus(); item.takeFocus() }
    }

    // Instantiator (e não Repeater): o compositor não é um Item. Cada
    // ShellSurfaceItem vai para a camada da janela.
    Instantiator {
        id: itensJogo
        model: compositor.superficies
        delegate: ShellSurfaceItem {
            required property var modelData
            required property int index
            parent: compositor.camada
            anchors.fill: parent
            shellSurface: modelData
            autoCreatePopupItems: true
            // Só a de cima aparece; as outras (diálogos antigos) ficam escondidas.
            visible: index === compositor.superficies.length - 1
            onSurfaceDestroyed: compositor.superficies = compositor.superficies.filter(s => s !== modelData)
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

    XdgShell {
        onToplevelCreated: (toplevel, xdgSurface) => {
            console.info("aspis.compositor: janela nova:", toplevel.title, toplevel.appId, "pid", xdgSurface.surface.client.processId)
            compositor.superficies = compositor.superficies.concat([xdgSurface])
            compositor.superficieNova()
        }
    }
}
