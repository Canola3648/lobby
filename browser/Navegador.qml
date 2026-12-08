// Janela do navegador: barra de endereço em cima, página no meio e dicas
// embaixo. Com controle: cursor na tela (analógico esquerdo), A clica,
// analógico direito rola, L/R voltam/avançam, botão de cima abre o endereço,
// + abre o menu. Campos de texto da página usam o teclado virtual do shell.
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

    function endereco(texto) {
        const t = texto.trim()
        if (t === "") return ""
        if (/^[a-z]+:\/\//i.test(t)) return t
        // "exemplo.com" ou "exemplo.com/caminho" sem espaços: endereço; o resto: pesquisa.
        if (!/\s/.test(t) && /^[^\/]+\.[a-z]{2,}(\/.*)?$/i.test(t)) return "https://" + t
        return "https://duckduckgo.com/?q=" + encodeURIComponent(t)
    }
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
            var texto = ['text', 'search', 'email', 'url', 'password', 'tel', 'number', ''];
            if (!(e.isContentEditable || t === 'textarea' || (t === 'input' && texto.indexOf(tipo) >= 0))) return null;
            var nome = (e.name || '').toLowerCase();
            return { valor: e.isContentEditable ? e.innerText : e.value, senha: tipo === 'password',
                     rotulo: e.placeholder || e.getAttribute('aria-label') || '',
                     enviar: !!e.form && (tipo === 'search' || ['q', 'query', 'search', 's'].indexOf(nome) >= 0) };
        })()`, (r) => {
            if (!r) return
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
        { nome: "Aumentar o zoom", acao: () => pagina.zoomFactor = Math.min(3, pagina.zoomFactor + 0.1) },
        { nome: "Diminuir o zoom", acao: () => pagina.zoomFactor = Math.max(0.5, pagina.zoomFactor - 0.1) },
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
                else if (nome === "confirmar") { janela.menuAberto = false; janela.opcoesMenu[janela.itemMenu].acao() }
                return
            }
            if (nome === "voltar" || nome === "l") { if (pagina.canGoBack) pagina.goBack() }
            else if (nome === "r") { if (pagina.canGoForward) pagina.goForward() }
            else if (nome === "cima") janela.abrirEndereco()
            else if (nome === "esquerda") pagina.reload()
            else if (nome === "mais") { janela.itemMenu = 0; janela.menuAberto = true }
        }
    }
    // No menu, o cursor não anda: o analógico/direcional escolhe a opção.
    Timer {
        interval: 180; repeat: true
        running: janela.menuAberto
        property real ultimoY: controle.cursor.y
        onTriggered: {
            const d = controle.cursor.y - ultimoY
            if (Math.abs(d) > 6) janela.itemMenu = Math.max(0, Math.min(janela.opcoesMenu.length - 1, janela.itemMenu + (d > 0 ? 1 : -1)))
            ultimoY = controle.cursor.y
        }
    }

    WebEngineProfile {
        id: perfil
        storageName: "lblaunch"
        offTheRecord: false
        httpAcceptLanguage: "pt-BR,pt;q=0.9,en;q=0.6"
        // Downloads vão para a pasta Downloads (XDG), que é o padrão do perfil.
        onDownloadRequested: (download) => download.accept()
    }

    // --- Barra de endereço ------------------------------------------------------
    Rectangle {
        id: barra
        width: parent.width; height: 56 * janela.s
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
        Component.onCompleted: forceActiveFocus()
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
                    { b: "L", t: "Voltar" }, { b: "R", t: "Avançar" }, { b: controle.rotulos.cima, t: "Endereço" },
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
    Item {
        z: 10
        visible: controle.cursorVisivel && !janela.menuAberto
        x: controle.cursor.x - 6; y: controle.cursor.y - 6
        Rectangle { width: 24 * janela.s; height: 24 * janela.s; radius: width / 2; color: Qt.rgba(0.35, 0.85, 0.64, 0.35); border { color: "white"; width: 2 } }
        Rectangle { x: (12 * janela.s) - 3; y: (12 * janela.s) - 3; width: 6; height: 6; radius: 3; color: "white" }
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
