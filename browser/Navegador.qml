// Janela do navegador: barra de endereço em cima, página no meio e dicas
// embaixo. Com controle: cursor na tela (analógico esquerdo ou direcional),
// confirmar clica, voltar (ou L) volta a página, R avança, analógico direito
// rola, botão de cima abre o endereço, botão da esquerda recarrega, + abre o
// menu. Campos de texto da página usam o teclado virtual do shell. Teclado:
// Alt+←/→, F5, Ctrl+L e Esc.
import QtQuick
import QtQuick.Window
import QtWebEngine

Window {
    id: janela
    width: 1280; height: 720
    visible: true
    visibility: Window.FullScreen
    color: cores.fundo
    title: pagina.title || "Navegador"

    property string enderecoInicial: ""
    readonly property url paginaInicial: "qrc:/qt/qml/Lobby/Navegador/inicio.html"
    property bool menuAberto: false
    property int itemMenu: 0
    // Campo da página esperando o texto do teclado do shell.
    property bool editandoCampo: false
    property bool enviarDepois: false
    // Escala: a interface foi desenhada para 1280×720.
    readonly property real s: Math.min(width / 1280, height / 720)

    QtObject {
        id: cores
        readonly property color fundo: "#2B2B2F"
        readonly property color barra: "#232327"
        readonly property color texto: "#EDEDF0"
        readonly property color suave: "#A5A5AD"
        readonly property color linha: "#47474E"
        readonly property color destaque: "#58D8A4"
    }

    Binding { target: controle; property: "pausado"; value: tecladoShell.aberto }
    Binding { target: controle; property: "modoMenu"; value: janela.menuAberto }

    // Zoom: as páginas são mostradas como numa tela de 1280×720 (no Full HD,
    // 150%), para ler de longe; o menu aumenta ou diminui a partir daí.
    property real fatorZoom: 1.0
    readonly property real zoom: Math.max(0.5, Math.min(4, Math.max(1, janela.s) * fatorZoom))
    function aplicarZoom() { if (Math.abs(pagina.zoomFactor - zoom) > 0.001) pagina.zoomFactor = zoom }
    onZoomChanged: aplicarZoom()

    // Aviso curto no canto (downloads).
    function avisar(texto) { aviso.texto = texto; aviso.visible = true; fimAviso.restart() }

    function endereco(texto) {
        const t = texto.trim()
        if (t === "") return ""
        if (/^[a-z]+:\/\//i.test(t)) return t
        // "exemplo.com" ou "exemplo.com/caminho" sem espaços: endereço; o resto: pesquisa.
        if (!/\s/.test(t) && /^[^\/]+\.[a-z]{2,}(\/.*)?$/i.test(t)) return "https://" + t
        return "https://duckduckgo.com/?q=" + encodeURIComponent(t)
    }
    function abrir(texto) { const e = endereco(String(texto)); if (e) pagina.url = e }
    function abrirEndereco() {
        editandoCampo = false
        if (!tecladoShell.pedir("Insira um endereço ou pesquise.", pagina.url.toString().startsWith("qrc:") ? "" : pagina.url.toString(), false))
            barraEndereco.forceActiveFocus()
    }
    // Depois de um clique do controle: se caiu num campo de texto, pede o texto ao shell.
    function verCampo() {
        pagina.runJavaScript(`(function () {
            var e = document.activeElement; if (!e) return null;
            var t = (e.tagName || '').toLowerCase(), tipo = (e.type || '').toLowerCase();
            if (t === 'select') return (e.multiple || e.size > 1) ? null : { lista: true };
            var texto = ['text', 'search', 'email', 'url', 'password', 'tel', 'number', ''];
            if (!(e.isContentEditable || t === 'textarea' || (t === 'input' && texto.indexOf(tipo) >= 0))) return null;
            var nome = (e.name || '').toLowerCase();
            return { valor: e.isContentEditable ? e.innerText : e.value, senha: tipo === 'password',
                     rotulo: e.placeholder || e.getAttribute('aria-label') || '',
                     enviar: !!e.form && (tipo === 'search' || ['q', 'query', 'search', 's'].indexOf(nome) >= 0) };
        })()`, (r) => {
            if (!r) return
            if (r.lista) { controle.modoLista = true; return }
            editandoCampo = true
            enviarDepois = r.enviar
            if (!tecladoShell.pedir(r.rotulo || (r.senha ? "Insira a senha." : "Insira o texto."), r.valor, r.senha)) editandoCampo = false
        })
    }
    function preencherCampo(texto) {
        pagina.runJavaScript(`(function (v, enviar) {
            var e = document.activeElement; if (!e) return;
            if (e.isContentEditable) e.innerText = v; else e.value = v;
            e.dispatchEvent(new Event('input', { bubbles: true }));
            e.dispatchEvent(new Event('change', { bubbles: true }));
            if (enviar && e.form) { if (e.form.requestSubmit) e.form.requestSubmit(); else e.form.submit(); }
        })(${JSON.stringify(texto)}, ${enviarDepois})`)
    }

    readonly property var opcoesMenu: [
        { nome: "Página inicial", acao: () => pagina.url = paginaInicial },
        { nome: "Recarregar", acao: () => pagina.reload() },
        { nome: "Aumentar o zoom", acao: () => janela.fatorZoom = Math.min(2.5, janela.fatorZoom + 0.1) },
        { nome: "Diminuir o zoom", acao: () => janela.fatorZoom = Math.max(0.5, janela.fatorZoom - 0.1) },
        { nome: "Zoom normal", acao: () => janela.fatorZoom = 1.0 },
        { nome: "Fechar o navegador", acao: () => Qt.quit() }
    ]

    Connections {
        target: tecladoShell
        function onRespondido(texto) {
            if (janela.editandoCampo) janela.preencherCampo(texto)
            else { const e = janela.endereco(texto); if (e) pagina.url = e }
            janela.editandoCampo = false
        }
        function onCancelado() { janela.editandoCampo = false }
    }
    Connections {
        target: controle
        function onClicou() { if (!janela.menuAberto) Qt.callLater(janela.verCampo) }
        function onBotao(nome) {
            if (janela.menuAberto) {
                if (nome === "voltar" || nome === "mais") janela.menuAberto = false
                else if (nome === "acima") janela.itemMenu = Math.max(0, janela.itemMenu - 1)
                else if (nome === "abaixo") janela.itemMenu = Math.min(janela.opcoesMenu.length - 1, janela.itemMenu + 1)
                else if (nome === "confirmar") { janela.menuAberto = false; janela.opcoesMenu[janela.itemMenu].acao() }
                return
            }
            // Vídeo em tela cheia: voltar sai da tela cheia.
            if (nome === "voltar" && pagina.isFullScreen) { pagina.triggerWebAction(WebEngineView.ExitFullScreen); return }
            if (nome === "voltar" || nome === "l") { if (pagina.canGoBack) pagina.goBack() }
            else if (nome === "r") { if (pagina.canGoForward) pagina.goForward() }
            else if (nome === "cima") janela.abrirEndereco()
            else if (nome === "esquerda") pagina.reload()
            else if (nome === "mais") { janela.itemMenu = 0; janela.menuAberto = true }
        }
    }
    // Teclado físico.
    Shortcut { sequences: ["Alt+Left", StandardKey.Back]; onActivated: if (pagina.canGoBack) pagina.goBack() }
    Shortcut { sequences: ["Alt+Right", StandardKey.Forward]; onActivated: if (pagina.canGoForward) pagina.goForward() }
    Shortcut { sequences: ["F5", "Ctrl+R"]; onActivated: pagina.reload() }
    Shortcut { sequences: ["Ctrl+L", "F6"]; onActivated: { barraEndereco.forceActiveFocus(); barraEndereco.selectAll() } }
    Shortcut { sequences: ["Ctrl++", "Ctrl+="]; onActivated: janela.fatorZoom = Math.min(2.5, janela.fatorZoom + 0.1) }
    Shortcut { sequence: "Ctrl+-"; onActivated: janela.fatorZoom = Math.max(0.5, janela.fatorZoom - 0.1) }
    Shortcut { sequence: "Ctrl+0"; onActivated: janela.fatorZoom = 1.0 }

    WebEngineProfile {
        id: perfil
        storageName: "lblaunch"
        httpAcceptLanguage: "pt-BR,pt;q=0.9,en;q=0.6"
        // Downloads vão para a pasta Downloads (XDG), que é o padrão do perfil.
        onDownloadRequested: (download) => {
            download.accept()
            janela.avisar("Baixando " + download.downloadFileName + "…")
        }
        onDownloadFinished: (download) => {
            if (download.state === WebEngineDownloadRequest.DownloadCompleted)
                janela.avisar(download.downloadFileName + " foi salvo em Downloads.")
            else if (download.state === WebEngineDownloadRequest.DownloadInterrupted)
                janela.avisar("Não foi possível baixar " + download.downloadFileName + ".")
        }
    }

    // --- Barra de endereço ------------------------------------------------------
    Rectangle {
        id: barra
        // Some com o vídeo em tela cheia.
        width: parent.width; height: pagina.isFullScreen ? 0 : 56 * janela.s
        visible: height > 0
        color: cores.barra
        z: 2
        Row {
            x: 16 * janela.s; anchors.verticalCenter: parent.verticalCenter
            spacing: 6 * janela.s
            Repeater {
                model: [
                    { t: "‹", ativo: pagina.canGoBack, f: () => pagina.goBack() },
                    { t: "›", ativo: pagina.canGoForward, f: () => pagina.goForward() },
                    { t: pagina.loading ? "×" : "⟳", ativo: true, f: () => pagina.loading ? pagina.stop() : pagina.reload() }
                ]
                Rectangle {
                    required property var modelData
                    width: 40 * janela.s; height: 40 * janela.s; radius: width / 2
                    color: area.containsMouse ? cores.linha : "transparent"
                    opacity: modelData.ativo ? 1 : 0.35
                    Text { anchors.centerIn: parent; text: parent.modelData.t; color: cores.texto; font.pixelSize: 24 * janela.s }
                    MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; onClicked: if (parent.modelData.ativo) parent.modelData.f() }
                }
            }
        }
        Rectangle {
            x: 160 * janela.s; width: parent.width - x - 16 * janela.s; height: 40 * janela.s
            anchors.verticalCenter: parent.verticalCenter
            color: cores.fundo
            border { color: barraEndereco.activeFocus ? cores.destaque : cores.linha; width: 2 }
            TextInput {
                id: barraEndereco
                x: 14 * janela.s; width: parent.width - 28 * janela.s
                anchors.verticalCenter: parent.verticalCenter
                text: pagina.url.toString().startsWith("qrc:") ? "" : pagina.url.toString()
                color: cores.texto
                font.pixelSize: 16 * janela.s
                clip: true
                selectByMouse: true
                onAccepted: { const e = janela.endereco(text); if (e) pagina.url = e; pagina.forceActiveFocus() }
                Keys.onEscapePressed: { text = Qt.binding(() => pagina.url.toString().startsWith("qrc:") ? "" : pagina.url.toString()); pagina.forceActiveFocus() }
                Text {
                    visible: !barraEndereco.text && !barraEndereco.activeFocus
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Pesquise ou digite um endereço"
                    color: cores.suave
                    font.pixelSize: 16 * janela.s
                }
            }
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width * pagina.loadProgress / 100; height: 3
            color: cores.destaque
            visible: pagina.loading
        }
    }

    WebEngineView {
        id: pagina
        anchors { top: barra.bottom; bottom: dicas.top; left: parent.left; right: parent.right }
        profile: perfil
        url: janela.enderecoInicial ? janela.endereco(janela.enderecoInicial) : janela.paginaInicial
        settings.fullScreenSupportEnabled: true
        onFullScreenRequested: (pedido) => pedido.accept()
        // Janelas novas (target=_blank) abrem na mesma aba.
        onNewWindowRequested: (pedido) => pagina.url = pedido.requestedUrl
        // O Chromium guarda o zoom por site: vale o do navegador em todos.
        onUrlChanged: Qt.callLater(janela.aplicarZoom)
        onLoadingChanged: Qt.callLater(janela.aplicarZoom)
        Component.onCompleted: { janela.aplicarZoom(); forceActiveFocus() }
    }

    // --- Dicas ------------------------------------------------------------------
    Rectangle {
        id: dicas
        anchors.bottom: parent.bottom
        width: parent.width; height: controle.conectado && !pagina.isFullScreen ? 48 * janela.s : 0
        visible: height > 0
        color: cores.barra
        Row {
            anchors { right: parent.right; rightMargin: 24 * janela.s; verticalCenter: parent.verticalCenter }
            spacing: 22 * janela.s
            Repeater {
                model: [
                    { b: controle.rotulos.voltar, t: "Voltar" }, { b: controle.rotulos.r, t: "Avançar" },
                    { b: controle.rotulos.esquerda, t: "Recarregar" }, { b: controle.rotulos.cima, t: "Endereço" },
                    { b: controle.rotulos.mais, t: "Menu" }, { b: controle.rotulos.confirmar, t: "Clicar" }
                ]
                Row {
                    required property var modelData
                    spacing: 8 * janela.s
                    Rectangle {
                        width: Math.max(26 * janela.s, rotulo.width + 12 * janela.s); height: 26 * janela.s; radius: height / 2
                        color: cores.texto
                        anchors.verticalCenter: parent.verticalCenter
                        Text { id: rotulo; anchors.centerIn: parent; text: parent.parent.modelData.b; color: cores.barra; font { pixelSize: 13 * janela.s; weight: Font.Bold } }
                    }
                    Text { anchors.verticalCenter: parent.verticalCenter; text: parent.modelData.t; color: cores.texto; font.pixelSize: 15 * janela.s }
                }
            }
        }
    }

    // --- Cursor do controle -------------------------------------------------------
    // Centrado no ponto do clique; contorno escuro para aparecer em página clara.
    Item {
        z: 10
        visible: controle.cursorVisivel && !janela.menuAberto
        x: controle.cursor.x; y: controle.cursor.y
        Rectangle {
            anchors.centerIn: parent
            width: 30 * janela.s; height: width; radius: width / 2
            color: Qt.rgba(0.35, 0.85, 0.64, 0.30)
            border { color: Qt.rgba(0, 0, 0, 0.55); width: 1 }
            Rectangle { anchors.centerIn: parent; width: parent.width - 2; height: width; radius: width / 2; color: "transparent"; border { color: "white"; width: Math.max(2, 2 * janela.s) } }
        }
        Rectangle { anchors.centerIn: parent; width: 8 * janela.s; height: width; radius: width / 2; color: "white"; border { color: Qt.rgba(0, 0, 0, 0.6); width: 1 } }
    }

    // --- Aviso (downloads) ----------------------------------------------------------
    Rectangle {
        id: aviso
        property string texto
        visible: false
        z: 15
        anchors { left: parent.left; bottom: dicas.top; margins: 16 * janela.s }
        width: textoAviso.width + 40 * janela.s; height: 52 * janela.s
        color: "#3A3A40"
        Text { id: textoAviso; anchors.centerIn: parent; text: aviso.texto; color: cores.texto; font.pixelSize: 16 * janela.s }
        Timer { id: fimAviso; interval: 4000; onTriggered: aviso.visible = false }
    }

    // --- Menu (+) -------------------------------------------------------------------
    Rectangle {
        anchors.fill: parent
        visible: janela.menuAberto
        color: Qt.rgba(0.08, 0.08, 0.09, 0.6)
        z: 20
        MouseArea { anchors.fill: parent; onClicked: janela.menuAberto = false }
        Rectangle {
            anchors.centerIn: parent
            width: 420 * janela.s; height: coluna.height + 32 * janela.s
            color: "#3A3A40"
            Column {
                id: coluna
                y: 16 * janela.s; width: parent.width
                Repeater {
                    model: janela.opcoesMenu
                    Rectangle {
                        required property var modelData
                        required property int index
                        width: coluna.width; height: 54 * janela.s
                        color: janela.itemMenu === index ? cores.barra : "transparent"
                        border { color: janela.itemMenu === index ? cores.destaque : "transparent"; width: 3 }
                        Text { x: 24 * janela.s; anchors.verticalCenter: parent.verticalCenter; text: parent.modelData.nome; color: cores.texto; font.pixelSize: 18 * janela.s }
                        MouseArea {
                            anchors.fill: parent; hoverEnabled: true
                            onEntered: janela.itemMenu = parent.index
                            onClicked: { janela.menuAberto = false; parent.modelData.acao() }
                        }
                    }
                }
            }
        }
    }
}
