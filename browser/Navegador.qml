// Janela do navegador: barra de endereço em cima, página no meio e dicas
// embaixo. Com controle: cursor na tela (analógico esquerdo ou direcional),
// confirmar clica, voltar (ou L) volta a página, R avança, analógico direito
// rola, botão de cima abre o endereço, botão da esquerda recarrega, + abre o
// menu (favoritos, bloqueio de anúncios, limpar dados). Campos de texto da
// página usam o teclado virtual do shell. Teclado: Alt+←/→, F5, Ctrl+L,
// Ctrl+D (favorito) e Esc.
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
    property string avisoInicial: ""
    readonly property url paginaInicial: "qrc:/qt/qml/Lobby/Navegador/inicio.html"
    // Painel por cima da página: "" (nenhum), "menu", "favoritos" ou "limpar".
    property string painel: ""
    readonly property bool menuAberto: painel !== ""
    property int itemMenu: 0
    readonly property bool naPaginaInicial: pagina.url.toString().startsWith("qrc:")
    readonly property bool favorito: !naPaginaInicial && favoritos.lista && favoritos.contem(pagina.url.toString())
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

    // Aviso curto no canto (downloads, favoritos).
    function avisar(texto) { aviso.texto = texto; aviso.visible = true; fimAviso.restart() }
    Component.onCompleted: if (avisoInicial) avisar(avisoInicial)

    function abrirPainel(nome) { itemMenu = 0; painel = nome }
    function alternarFavorito() {
        if (naPaginaInicial) return
        const endereco = pagina.url.toString()
        if (favoritos.contem(endereco)) { favoritos.remover(endereco); avisar("Removido dos favoritos.") }
        else { favoritos.adicionar(pagina.title, endereco); avisar("Adicionado aos favoritos.") }
    }

    // --- Bloqueio de anúncios -----------------------------------------------------
    // A rede é filtrada no C++ (Bloqueador); aqui só o CSS que esconde os
    // espaços dos anúncios: o geral entra em todas as páginas (script do
    // perfil) e o de cada site, quando a página termina de carregar.
    function atualizarCssAnuncios() {
        perfil.userScripts.clear()
        if (!bloqueador.ativo || !bloqueador.cssGeral) return
        const script = WebEngine.script()
        script.name = "lblaunch-anuncios"
        script.injectionPoint = WebEngineScript.DocumentReady
        script.worldId = WebEngineScript.ApplicationWorld
        script.runsOnSubFrames = false
        script.sourceCode = "(function(){var s=document.createElement('style');s.id='lblaunch-anuncios';s.textContent="
            + JSON.stringify(bloqueador.cssGeral) + ";(document.head||document.documentElement).appendChild(s);})()"
        perfil.userScripts.insert(script)
    }
    function cssDoSite() {
        if (!bloqueador.ativo || naPaginaInicial) return
        const css = bloqueador.cssDoSite(pagina.url.toString().replace(/^[a-z]+:\/\/([^\/:]+).*$/i, "$1").toLowerCase())
        if (css) pagina.runJavaScript("(function(){var s=document.createElement('style');s.textContent=" + JSON.stringify(css)
                                      + ";(document.head||document.documentElement).appendChild(s);})()", WebEngineScript.ApplicationWorld, () => {})
    }
    Connections {
        target: bloqueador
        function onRegrasChanged() { janela.atualizarCssAnuncios() }
        function onAtivoChanged() { janela.atualizarCssAnuncios(); pagina.reload() }
    }

    // Favoritos na página inicial (lista de links que o cursor alcança).
    function mostrarFavoritosNoInicio() {
        if (!naPaginaInicial) return
        pagina.runJavaScript("window.mostrarFavoritos && window.mostrarFavoritos(" + JSON.stringify(favoritos.lista) + ")")
    }
    Connections {
        target: favoritos
        function onListaChanged() { janela.mostrarFavoritosNoInicio() }
    }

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

    // Itens do painel aberto: { nome, detalhe, acao, remover }.
    readonly property var opcoesMenu: painel === "favoritos" ? opcoesFavoritos
                                    : painel === "limpar" ? opcoesLimpar : opcoesPrincipais
    readonly property var opcoesPrincipais: [
        { nome: "Página inicial", acao: () => pagina.url = paginaInicial },
        { nome: "Favoritos", detalhe: favoritos.lista.length ? String(favoritos.lista.length) : "", acao: () => janela.abrirPainel("favoritos"), manter: true },
        naPaginaInicial ? null
            : { nome: favorito ? "Remover dos favoritos" : "Adicionar aos favoritos", acao: () => janela.alternarFavorito() },
        { nome: "Recarregar", acao: () => pagina.reload() },
        { nome: "Aumentar o zoom", detalhe: Math.round(zoom * 100) + "%", acao: () => janela.fatorZoom = Math.min(2.5, janela.fatorZoom + 0.1), manter: true },
        { nome: "Diminuir o zoom", acao: () => janela.fatorZoom = Math.max(0.5, janela.fatorZoom - 0.1), manter: true },
        { nome: "Zoom normal", acao: () => janela.fatorZoom = 1.0 },
        { nome: "Bloquear anúncios",
          detalhe: bloqueador.ativo ? (bloqueador.bloqueadosNaPagina > 0 ? "Sim · " + bloqueador.bloqueadosNaPagina + " nesta página" : "Sim") : "Não",
          acao: () => bloqueador.ativo = !bloqueador.ativo, manter: true },
        { nome: "Limpar dados de navegação", acao: () => janela.abrirPainel("limpar"), manter: true },
        { nome: "Fechar o navegador", acao: () => Qt.quit() }
    ].filter(o => o !== null)
    readonly property var opcoesFavoritos: favoritos.lista.length === 0
        ? [{ nome: "Nenhum favorito ainda.", detalhe: "", acao: () => {}, manter: true }]
        : favoritos.lista.map(f => ({ nome: f.titulo, detalhe: f.endereco.replace(/^https?:\/\/(www\.)?/, "").replace(/\/.*$/, ""),
                                      acao: () => pagina.url = f.endereco, remover: () => favoritos.remover(f.endereco) }))
    readonly property var opcoesLimpar: [
        { nome: "Cancelar", acao: () => {} },
        { nome: "Apagar os dados", acao: () => dadosNavegacao.limparEReabrir(naPaginaInicial ? "" : pagina.url.toString()) }
    ]
    readonly property string tituloPainel: painel === "favoritos" ? "Favoritos"
        : painel === "limpar" ? "Apagar cookies, cache, histórico e dados salvos pelos sites? Os favoritos continuam. O navegador vai reabrir." : ""
    function escolher(indice) {
        const o = opcoesMenu[indice]
        if (!o) return
        if (!o.manter) painel = ""
        o.acao()
        itemMenu = Math.min(itemMenu, opcoesMenu.length - 1)
    }
    function removerItem(indice) {
        const o = opcoesMenu[indice]
        if (!o || !o.remover) return
        o.remover()
        itemMenu = Math.max(0, Math.min(itemMenu, opcoesMenu.length - 1))
        avisar("Removido dos favoritos.")
    }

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
                // Voltar: dos favoritos e do "limpar" volta ao menu; do menu, fecha.
                if (nome === "voltar") janela.painel === "menu" ? janela.painel = "" : janela.abrirPainel("menu")
                else if (nome === "mais") janela.painel = ""
                else if (nome === "acima") janela.itemMenu = Math.max(0, janela.itemMenu - 1)
                else if (nome === "abaixo") janela.itemMenu = Math.min(janela.opcoesMenu.length - 1, janela.itemMenu + 1)
                else if (nome === "confirmar") janela.escolher(janela.itemMenu)
                else if (nome === "esquerda" && janela.painel === "favoritos") janela.removerItem(janela.itemMenu)
                return
            }
            // Vídeo em tela cheia: voltar sai da tela cheia.
            if (nome === "voltar" && pagina.isFullScreen) { pagina.triggerWebAction(WebEngineView.ExitFullScreen); return }
            if (nome === "voltar" || nome === "l") { if (pagina.canGoBack) pagina.goBack() }
            else if (nome === "r") { if (pagina.canGoForward) pagina.goForward() }
            else if (nome === "cima") janela.abrirEndereco()
            else if (nome === "esquerda") pagina.reload()
            else if (nome === "mais") janela.abrirPainel("menu")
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
    Shortcut { sequence: "Ctrl+D"; onActivated: janela.alternarFavorito() }
    Shortcut { sequence: "Ctrl+B"; onActivated: janela.abrirPainel("favoritos") }

    WebEngineProfile {
        id: perfil
        objectName: "perfil" // o main liga aqui o bloqueador de anúncios
        storageName: "lblaunch"
        // Caminhos explícitos: "Limpar dados de navegação" apaga estas pastas.
        persistentStoragePath: dadosNavegacao.pastaDados
        cachePath: dadosNavegacao.pastaCache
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
            x: 160 * janela.s; width: parent.width - x - 70 * janela.s; height: 40 * janela.s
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
        // Estrela: adiciona ou tira dos favoritos (mouse; no controle, pelo menu).
        Rectangle {
            anchors { right: parent.right; rightMargin: 16 * janela.s; verticalCenter: parent.verticalCenter }
            width: 40 * janela.s; height: width; radius: width / 2
            color: areaEstrela.containsMouse ? cores.linha : "transparent"
            opacity: janela.naPaginaInicial ? 0.35 : 1
            Text { anchors.centerIn: parent; text: janela.favorito ? "★" : "☆"; color: janela.favorito ? cores.destaque : cores.texto; font.pixelSize: 24 * janela.s }
            MouseArea { id: areaEstrela; anchors.fill: parent; hoverEnabled: true; onClicked: janela.alternarFavorito() }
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
        onLoadingChanged: (pedido) => {
            Qt.callLater(janela.aplicarZoom)
            if (pedido.status === WebEngineLoadingInfo.LoadStartedStatus) bloqueador.novaPagina()
            else if (pedido.status === WebEngineLoadingInfo.LoadSucceededStatus) { janela.cssDoSite(); janela.mostrarFavoritosNoInicio() }
        }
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
                model: janela.painel === "favoritos" && favoritos.lista.length > 0
                    ? [{ b: controle.rotulos.esquerda, t: "Remover" }, { b: controle.rotulos.voltar, t: "Voltar" }, { b: controle.rotulos.confirmar, t: "Abrir" }]
                    : janela.menuAberto
                    ? [{ b: controle.rotulos.voltar, t: "Voltar" }, { b: controle.rotulos.confirmar, t: "OK" }]
                    : [{ b: controle.rotulos.voltar, t: "Voltar" }, { b: controle.rotulos.r, t: "Avançar" },
                       { b: controle.rotulos.esquerda, t: "Recarregar" }, { b: controle.rotulos.cima, t: "Endereço" },
                       { b: controle.rotulos.mais, t: "Menu" }, { b: controle.rotulos.confirmar, t: "Clicar" }]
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

    // --- Painel: menu (+), favoritos e confirmação de limpar ------------------------
    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: dicas.top }
        visible: janela.menuAberto
        color: Qt.rgba(0.08, 0.08, 0.09, 0.6)
        z: 20
        MouseArea { anchors.fill: parent; onClicked: janela.painel = "" }
        Rectangle {
            id: quadroPainel
            anchors.centerIn: parent
            width: (janela.painel === "menu" ? 460 : 640) * janela.s
            height: Math.min(parent.height - 32 * janela.s,
                             (tituloPainel.visible ? tituloPainel.implicitHeight + 36 * janela.s : 0) + janela.opcoesMenu.length * 50 * janela.s + 32 * janela.s)
            color: "#3A3A40"
            MouseArea { anchors.fill: parent } // clique no quadro não fecha
            Text {
                id: tituloPainel
                visible: text !== ""
                x: 24 * janela.s; y: 20 * janela.s; width: parent.width - 48 * janela.s
                text: janela.tituloPainel
                color: cores.texto
                wrapMode: Text.WordWrap
                font.pixelSize: (janela.painel === "favoritos" ? 22 : 18) * janela.s
            }
            ListView {
                id: listaPainel
                anchors { fill: parent; topMargin: 16 * janela.s + (tituloPainel.visible ? tituloPainel.implicitHeight + 36 * janela.s : 0); bottomMargin: 16 * janela.s }
                clip: true
                model: janela.opcoesMenu
                currentIndex: janela.itemMenu
                highlightMoveDuration: 0
                boundsBehavior: Flickable.StopAtBounds
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: listaPainel.width; height: 50 * janela.s
                    color: janela.itemMenu === index ? cores.barra : "transparent"
                    border { color: janela.itemMenu === index ? cores.destaque : "transparent"; width: 3 }
                    Text {
                        x: 24 * janela.s; width: parent.width - x - detalhe.width - 40 * janela.s
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.modelData.nome; elide: Text.ElideRight
                        color: cores.texto; font.pixelSize: 18 * janela.s
                    }
                    Text {
                        id: detalhe
                        anchors { right: parent.right; rightMargin: 24 * janela.s; verticalCenter: parent.verticalCenter }
                        width: Math.min(implicitWidth, parent.width * 0.45); elide: Text.ElideRight
                        text: parent.modelData.detalhe ?? ""
                        color: cores.suave; font.pixelSize: 16 * janela.s
                    }
                    MouseArea {
                        anchors.fill: parent; hoverEnabled: true
                        onEntered: janela.itemMenu = parent.index
                        onClicked: janela.escolher(parent.index)
                    }
                }
            }
        }
    }
}
