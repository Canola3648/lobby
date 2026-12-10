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
    id: win
    width: 1280; height: 720
    visible: true
    visibility: Window.FullScreen
    color: colors.background
    title: page.title || "Browser"

    property string initialAddress: ""
    property string initialNotice: ""
    readonly property url startPage: "qrc:/qt/qml/Lobby/Browser/start.html"
    // Painel por cima da página: "" (nenhum), "menu", "favoritos" ou "limpar".
    property string panel: ""
    readonly property bool menuOpen: panel !== ""
    property int itemMenu: 0
    readonly property bool onStartPage: page.url.toString().startsWith("qrc:")
    readonly property bool favorite: !onStartPage && favorites.list && favorites.has(page.url.toString())
    // Campo da página esperando o texto do teclado do shell.
    property bool editingField: false
    property bool sendAfter: false
    // Escala: a interface foi desenhada para 1280×720.
    readonly property real s: Math.min(width / 1280, height / 720)

    QtObject {
        id: colors
        readonly property color background: "#2B2B2F"
        readonly property color barColor: "#232327"
        readonly property color caption: "#EDEDF0"
        readonly property color soft: "#A5A5AD"
        readonly property color row: "#47474E"
        readonly property color accent: "#58D8A4"
    }

    Binding { target: controller; property: "isPaused"; value: shellKeyboard.isOpen }
    Binding { target: controller; property: "menuMode"; value: win.menuOpen }

    // Zoom: as páginas são mostradas como numa tela de 1280×720 (no Full HD,
    // 150%), para ler de longe; o menu aumenta ou diminui a partir daí.
    property real zoomScale: 1.0
    readonly property real zoom: Math.max(0.5, Math.min(4, Math.max(1, win.s) * zoomScale))
    function applyZoom() { if (Math.abs(page.zoomFactor - zoom) > 0.001) page.zoomFactor = zoom }
    onZoomChanged: applyZoom()

    // Aviso curto no canto (downloads, favoritos).
    function notify(caption) { notice.caption = caption; notice.visible = true; noticeEnd.restart() }
    Component.onCompleted: if (initialNotice) notify(initialNotice)

    function openPanel(name) { itemMenu = 0; panel = name }
    function toggleFavorite() {
        if (onStartPage) return
        const address = page.url.toString()
        if (favorites.has(address)) { favorites.unregister(address); notify(qsTr("Removed from favorites.")) }
        else { favorites.addFriend(page.title, address); notify(qsTr("Added to favorites.")) }
    }

    // --- Bloqueio de anúncios -----------------------------------------------------
    // A rede é filtrada no C++ (Bloqueador); aqui só o CSS que esconde os
    // espaços dos anúncios: o geral entra em todas as páginas (script do
    // perfil) e o de cada site, quando a página termina de carregar.
    function updateAdsCss() {
        profile.userScripts.clear()
        if (!blocker.isActive || !blocker.generalCss) return
        const script = WebEngine.script()
        script.name = "lblaunch-ads"
        script.injectionPoint = WebEngineScript.DocumentReady
        script.worldId = WebEngineScript.ApplicationWorld
        script.runsOnSubFrames = false
        script.sourceCode = "(function(){var s=document.createElement('style');s.id='lblaunch-ads';s.textContent="
            + JSON.stringify(blocker.generalCss) + ";(document.head||document.documentElement).appendChild(s);})()"
        profile.userScripts.insert(script)
    }
    function siteCss() {
        if (!blocker.isActive || onStartPage) return
        const css = blocker.siteCss(page.url.toString().replace(/^[a-z]+:\/\/([^\/:]+).*$/i, "$1").toLowerCase())
        if (css) page.runJavaScript("(function(){var s=document.createElement('style');s.textContent=" + JSON.stringify(css)
                                      + ";(document.head||document.documentElement).appendChild(s);})()", WebEngineScript.ApplicationWorld, () => {})
    }
    Connections {
        target: blocker
        function onRulesChanged() { win.updateAdsCss() }
        function onIsActiveChanged() { win.updateAdsCss(); page.reload() }
    }

    // Favoritos na página inicial (lista de links que o cursor alcança).
    function showFavoritesOnStartPage() {
        if (!onStartPage) return
        const texts = { lang: qsTr("en"), page: qsTr("Home page"), title: qsTr("Browser"), search: qsTr("Search"),
                        query: qsTr("Search or type an address"),
                        help1: qsTr("The left stick (or the D-pad) moves the cursor and the right stick scrolls the page."),
                        help2: qsTr("L and R go back and forward. The top button opens the address bar and + opens the menu.") }
        page.runJavaScript("window.setTexts && window.setTexts(" + JSON.stringify(texts) + ");"
                           + "window.showFavorites && window.showFavorites(" + JSON.stringify(favorites.list) + ")")
    }
    Connections {
        target: favorites
        function onListChanged() { win.showFavoritesOnStartPage() }
    }

    function address(caption) {
        const t = caption.trim()
        if (t === "") return ""
        if (/^[a-z]+:\/\//i.test(t)) return t
        // "exemplo.com" ou "exemplo.com/caminho" sem espaços: endereço; o resto: pesquisa.
        if (!/\s/.test(t) && /^[^\/]+\.[a-z]{2,}(\/.*)?$/i.test(t)) return "https://" + t
        return "https://duckduckgo.com/?q=" + encodeURIComponent(t)
    }
    function open(caption) { const e = address(String(caption)); if (e) page.url = e }
    function openAddress() {
        editingField = false
        if (!shellKeyboard.request(qsTr("Enter an address or search."), page.url.toString().startsWith("qrc:") ? "" : page.url.toString(), false))
            addressBar.forceActiveFocus()
    }
    // Depois de um clique do controle: se caiu num campo de texto, pede o texto ao shell.
    function showField() {
        page.runJavaScript(`(function () {
            var e = document.activeElement; if (!e) return null;
            var t = (e.tagName || '').toLowerCase(), type = (e.type || '').toLowerCase();
            if (t === 'select') return (e.multiple || e.size > 1) ? null : { list: true };
            var textTypes = ['text', 'search', 'email', 'url', 'password', 'tel', 'number', ''];
            if (!(e.isContentEditable || t === 'textarea' || (t === 'input' && textTypes.indexOf(type) >= 0))) return null;
            var name = (e.name || '').toLowerCase();
            return { value: e.isContentEditable ? e.innerText : e.value, password: type === 'password',
                     label: e.placeholder || e.getAttribute('aria-label') || '',
                     send: !!e.form && (type === 'search' || ['q', 'query', 'search', 's'].indexOf(name) >= 0) };
        })()`, (r) => {
            if (!r) return
            if (r.list) { controller.listMode = true; return }
            editingField = true
            sendAfter = r.send
            if (!shellKeyboard.request(r.label || (r.password ? qsTr("Enter the password.") : qsTr("Enter the text.")), r.value, r.password)) editingField = false
        })
    }
    function fillField(caption) {
        page.runJavaScript(`(function (v, send) {
            var e = document.activeElement; if (!e) return;
            if (e.isContentEditable) e.innerText = v; else e.value = v;
            e.dispatchEvent(new Event('input', { bubbles: true }));
            e.dispatchEvent(new Event('change', { bubbles: true }));
            if (send && e.form) { if (e.form.requestSubmit) e.form.requestSubmit(); else e.form.submit(); }
        })(${JSON.stringify(caption)}, ${sendAfter})`)
    }

    // Itens do painel aberto: { nome, detalhe, acao, remover }.
    readonly property var menuOptions: panel === "favorites" ? favoritesOptions
                                    : panel === "clearAll" ? clearOptions : mainOptions
    readonly property var mainOptions: [
        { name: qsTr("Home page"), action: () => page.url = startPage },
        { name: qsTr("Favorites"), detail: favorites.list.length ? String(favorites.list.length) : "", action: () => win.openPanel("favorites"), keep: true },
        onStartPage ? null
            : { name: favorite ? qsTr("Remove from favorites") : qsTr("Add to favorites"), action: () => win.toggleFavorite() },
        { name: qsTr("Reload"), action: () => page.reload() },
        { name: qsTr("Zoom in"), detail: Math.round(zoom * 100) + "%", action: () => win.zoomScale = Math.min(2.5, win.zoomScale + 0.1), keep: true },
        { name: qsTr("Zoom out"), action: () => win.zoomScale = Math.max(0.5, win.zoomScale - 0.1), keep: true },
        { name: qsTr("Reset zoom"), action: () => win.zoomScale = 1.0 },
        { name: qsTr("Block ads"),
          detail: blocker.isActive ? (blocker.blockedInPage > 0 ? qsTr("Yes · ") + blocker.blockedInPage + qsTr(" on this page") : qsTr("Yes")) : qsTr("No"),
          action: () => blocker.isActive = !blocker.isActive, keep: true },
        { name: qsTr("Clear browsing data"), action: () => win.openPanel("clearAll"), keep: true },
        { name: qsTr("Close the browser"), action: () => Qt.quit() }
    ].filter(o => o !== null)
    readonly property var favoritesOptions: favorites.list.length === 0
        ? [{ name: qsTr("No favorites yet."), detail: "", action: () => {}, keep: true }]
        : favorites.list.map(f => ({ name: f.title, detail: f.address.replace(/^https?:\/\/(www\.)?/, "").replace(/\/.*$/, ""),
                                      action: () => page.url = f.address, unregister: () => favorites.unregister(f.address) }))
    readonly property var clearOptions: [
        { name: qsTr("Cancel"), action: () => {} },
        { name: qsTr("Delete the data"), action: () => navigationData.clearAndReopen(onStartPage ? "" : page.url.toString()) }
    ]
    readonly property string panelTitle: panel === "favorites" ? qsTr("Favorites")
        : panel === "clearAll" ? qsTr("Delete cookies, cache, history and data saved by websites? Your favorites are kept. The browser will reopen.") : ""
    function choose(idx) {
        const o = menuOptions[idx]
        if (!o) return
        if (!o.keep) panel = ""
        o.action()
        itemMenu = Math.min(itemMenu, menuOptions.length - 1)
    }
    function removeItem(idx) {
        const o = menuOptions[idx]
        if (!o || !o.unregister) return
        o.unregister()
        itemMenu = Math.max(0, Math.min(itemMenu, menuOptions.length - 1))
        notify(qsTr("Removed from favorites."))
    }

    Connections {
        target: shellKeyboard
        function onAnswered(caption) {
            if (win.editingField) win.fillField(caption)
            else { const e = win.address(caption); if (e) page.url = e }
            win.editingField = false
        }
        function onCancelled() { win.editingField = false }
    }
    Connections {
        target: controller
        function onTapped() { if (!win.menuOpen) Qt.callLater(win.showField) }
        function onBtn(name) {
            if (win.menuOpen) {
                // Voltar: dos favoritos e do "limpar" volta ao menu; do menu, fecha.
                if (name === "back") win.panel === "menu" ? win.panel = "" : win.openPanel("menu")
                else if (name === "plus") win.panel = ""
                else if (name === "above") win.itemMenu = Math.max(0, win.itemMenu - 1)
                else if (name === "below") win.itemMenu = Math.min(win.menuOptions.length - 1, win.itemMenu + 1)
                else if (name === "confirm") win.choose(win.itemMenu)
                else if (name === "left" && win.panel === "favorites") win.removeItem(win.itemMenu)
                return
            }
            // Vídeo em tela cheia: voltar sai da tela cheia.
            if (name === "back" && page.isFullScreen) { page.triggerWebAction(WebEngineView.ExitFullScreen); return }
            if (name === "back" || name === "l") { if (page.canGoBack) page.goBack() }
            else if (name === "r") { if (page.canGoForward) page.goForward() }
            else if (name === "up") win.openAddress()
            else if (name === "left") page.reload()
            else if (name === "plus") win.openPanel("menu")
        }
    }
    // Teclado físico.
    Shortcut { sequences: ["Alt+Left", StandardKey.Back]; onActivated: if (page.canGoBack) page.goBack() }
    Shortcut { sequences: ["Alt+Right", StandardKey.Forward]; onActivated: if (page.canGoForward) page.goForward() }
    Shortcut { sequences: ["F5", "Ctrl+R"]; onActivated: page.reload() }
    Shortcut { sequences: ["Ctrl+L", "F6"]; onActivated: { addressBar.forceActiveFocus(); addressBar.selectAll() } }
    Shortcut { sequences: ["Ctrl++", "Ctrl+="]; onActivated: win.zoomScale = Math.min(2.5, win.zoomScale + 0.1) }
    Shortcut { sequence: "Ctrl+-"; onActivated: win.zoomScale = Math.max(0.5, win.zoomScale - 0.1) }
    Shortcut { sequence: "Ctrl+0"; onActivated: win.zoomScale = 1.0 }
    Shortcut { sequence: "Ctrl+D"; onActivated: win.toggleFavorite() }
    Shortcut { sequence: "Ctrl+B"; onActivated: win.openPanel("favorites") }

    WebEngineProfile {
        id: profile
        objectName: "profile" // o main liga aqui o bloqueador de anúncios
        storageName: "lblaunch"
        // Caminhos explícitos: "Limpar dados de navegação" apaga estas pastas.
        persistentStoragePath: navigationData.dataFolder
        cachePath: navigationData.cacheFolder
        httpAcceptLanguage: "pt-BR,pt;q=0.9,en;q=0.6"
        // Downloads vão para a pasta Downloads (XDG), que é o padrão do perfil.
        onDownloadRequested: (download) => {
            download.accept()
            win.notify(qsTr("Downloading ") + download.downloadFileName + "…")
        }
        onDownloadFinished: (download) => {
            if (download.state === WebEngineDownloadRequest.DownloadCompleted)
                win.notify(download.downloadFileName + qsTr(" was saved to Downloads."))
            else if (download.state === WebEngineDownloadRequest.DownloadInterrupted)
                win.notify(qsTr("Could not download ") + download.downloadFileName + ".")
        }
    }

    // --- Barra de endereço ------------------------------------------------------
    Rectangle {
        id: barColor
        // Some com o vídeo em tela cheia.
        width: parent.width; height: page.isFullScreen ? 0 : 56 * win.s
        visible: height > 0
        color: colors.barColor
        z: 2
        Row {
            x: 16 * win.s; anchors.verticalCenter: parent.verticalCenter
            spacing: 6 * win.s
            Repeater {
                model: [
                    { t: "‹", isActive: page.canGoBack, f: () => page.goBack() },
                    { t: "›", isActive: page.canGoForward, f: () => page.goForward() },
                    { t: page.loading ? "×" : "⟳", isActive: true, f: () => page.loading ? page.stop() : page.reload() }
                ]
                Rectangle {
                    required property var modelData
                    width: 40 * win.s; height: 40 * win.s; radius: width / 2
                    color: area.containsMouse ? colors.row : "transparent"
                    opacity: modelData.isActive ? 1 : 0.35
                    Text { anchors.centerIn: parent; text: parent.modelData.t; color: colors.caption; font.pixelSize: 24 * win.s }
                    MouseArea { id: area; anchors.fill: parent; hoverEnabled: true; onClicked: if (parent.modelData.isActive) parent.modelData.f() }
                }
            }
        }
        Rectangle {
            x: 160 * win.s; width: parent.width - x - 70 * win.s; height: 40 * win.s
            anchors.verticalCenter: parent.verticalCenter
            color: colors.background
            border { color: addressBar.activeFocus ? colors.accent : colors.row; width: 2 }
            TextInput {
                id: addressBar
                x: 14 * win.s; width: parent.width - 28 * win.s
                anchors.verticalCenter: parent.verticalCenter
                text: page.url.toString().startsWith("qrc:") ? "" : page.url.toString()
                color: colors.caption
                font.pixelSize: 16 * win.s
                clip: true
                selectByMouse: true
                onAccepted: { const e = win.address(text); if (e) page.url = e; page.forceActiveFocus() }
                Keys.onEscapePressed: { text = Qt.binding(() => page.url.toString().startsWith("qrc:") ? "" : page.url.toString()); page.forceActiveFocus() }
                Text {
                    visible: !addressBar.text && !addressBar.activeFocus
                    anchors.verticalCenter: parent.verticalCenter
                    text: qsTr("Search or type an address")
                    color: colors.soft
                    font.pixelSize: 16 * win.s
                }
            }
        }
        // Estrela: adiciona ou tira dos favoritos (mouse; no controle, pelo menu).
        Rectangle {
            anchors { right: parent.right; rightMargin: 16 * win.s; verticalCenter: parent.verticalCenter }
            width: 40 * win.s; height: width; radius: width / 2
            color: starArea.containsMouse ? colors.row : "transparent"
            opacity: win.onStartPage ? 0.35 : 1
            Text { anchors.centerIn: parent; text: win.favorite ? "★" : "☆"; color: win.favorite ? colors.accent : colors.caption; font.pixelSize: 24 * win.s }
            MouseArea { id: starArea; anchors.fill: parent; hoverEnabled: true; onClicked: win.toggleFavorite() }
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width * page.loadProgress / 100; height: 3
            color: colors.accent
            visible: page.loading
        }
    }

    WebEngineView {
        id: page
        anchors { top: barColor.bottom; bottom: hints.top; left: parent.left; right: parent.right }
        profile: profile
        url: win.initialAddress ? win.address(win.initialAddress) : win.startPage
        settings.fullScreenSupportEnabled: true
        onFullScreenRequested: (currentRequest) => currentRequest.accept()
        // Janelas novas (target=_blank) abrem na mesma aba.
        onNewWindowRequested: (currentRequest) => page.url = currentRequest.requestedUrl
        // O Chromium guarda o zoom por site: vale o do navegador em todos.
        onUrlChanged: Qt.callLater(win.applyZoom)
        onLoadingChanged: (currentRequest) => {
            Qt.callLater(win.applyZoom)
            if (currentRequest.status === WebEngineLoadingInfo.LoadStartedStatus) blocker.newPage()
            else if (currentRequest.status === WebEngineLoadingInfo.LoadSucceededStatus) { win.siteCss(); win.showFavoritesOnStartPage() }
        }
        Component.onCompleted: { win.applyZoom(); forceActiveFocus() }
    }

    // --- Dicas ------------------------------------------------------------------
    Rectangle {
        id: hints
        anchors.bottom: parent.bottom
        width: parent.width; height: controller.connected && !page.isFullScreen ? 48 * win.s : 0
        visible: height > 0
        color: colors.barColor
        Row {
            anchors { right: parent.right; rightMargin: 24 * win.s; verticalCenter: parent.verticalCenter }
            spacing: 22 * win.s
            Repeater {
                model: win.panel === "favorites" && favorites.list.length > 0
                    ? [{ b: controller.labels.left, t: qsTr("Remove") }, { b: controller.labels.back, t: qsTr("Back") }, { b: controller.labels.confirm, t: qsTr("Open") }]
                    : win.menuOpen
                    ? [{ b: controller.labels.back, t: qsTr("Back") }, { b: controller.labels.confirm, t: "OK" }]
                    : [{ b: controller.labels.back, t: qsTr("Back") }, { b: controller.labels.r, t: qsTr("Forward") },
                       { b: controller.labels.left, t: qsTr("Reload") }, { b: controller.labels.up, t: qsTr("Address") },
                       { b: controller.labels.plus, t: "Menu" }, { b: controller.labels.confirm, t: qsTr("Click") }]
                Row {
                    required property var modelData
                    spacing: 8 * win.s
                    Rectangle {
                        width: Math.max(26 * win.s, label.width + 12 * win.s); height: 26 * win.s; radius: height / 2
                        color: colors.caption
                        anchors.verticalCenter: parent.verticalCenter
                        Text { id: label; anchors.centerIn: parent; text: parent.parent.modelData.b; color: colors.barColor; font { pixelSize: 13 * win.s; weight: Font.Bold } }
                    }
                    Text { anchors.verticalCenter: parent.verticalCenter; text: parent.modelData.t; color: colors.caption; font.pixelSize: 15 * win.s }
                }
            }
        }
    }

    // --- Cursor do controle -------------------------------------------------------
    // Centrado no ponto do clique; contorno escuro para aparecer em página clara.
    Item {
        z: 10
        visible: controller.showCursor && !win.menuOpen
        x: controller.cursor.x; y: controller.cursor.y
        Rectangle {
            anchors.centerIn: parent
            width: 30 * win.s; height: width; radius: width / 2
            color: Qt.rgba(0.35, 0.85, 0.64, 0.30)
            border { color: Qt.rgba(0, 0, 0, 0.55); width: 1 }
            Rectangle { anchors.centerIn: parent; width: parent.width - 2; height: width; radius: width / 2; color: "transparent"; border { color: "white"; width: Math.max(2, 2 * win.s) } }
        }
        Rectangle { anchors.centerIn: parent; width: 8 * win.s; height: width; radius: width / 2; color: "white"; border { color: Qt.rgba(0, 0, 0, 0.6); width: 1 } }
    }

    // --- Aviso (downloads) ----------------------------------------------------------
    Rectangle {
        id: notice
        property string caption
        visible: false
        z: 15
        anchors { left: parent.left; bottom: hints.top; margins: 16 * win.s }
        width: noticeText.width + 40 * win.s; height: 52 * win.s
        color: "#3A3A40"
        Text { id: noticeText; anchors.centerIn: parent; text: notice.caption; color: colors.caption; font.pixelSize: 16 * win.s }
        Timer { id: noticeEnd; interval: 4000; onTriggered: notice.visible = false }
    }

    // --- Painel: menu (+), favoritos e confirmação de limpar ------------------------
    Rectangle {
        anchors { left: parent.left; right: parent.right; top: parent.top; bottom: hints.top }
        visible: win.menuOpen
        color: Qt.rgba(0.08, 0.08, 0.09, 0.6)
        z: 20
        MouseArea { anchors.fill: parent; onClicked: win.panel = "" }
        Rectangle {
            id: panelFrame
            anchors.centerIn: parent
            width: (win.panel === "menu" ? 460 : 640) * win.s
            height: Math.min(parent.height - 32 * win.s,
                             (panelTitle.visible ? panelTitle.implicitHeight + 36 * win.s : 0) + win.menuOptions.length * 50 * win.s + 32 * win.s)
            color: "#3A3A40"
            MouseArea { anchors.fill: parent } // clique no quadro não fecha
            Text {
                id: panelTitle
                visible: text !== ""
                x: 24 * win.s; y: 20 * win.s; width: parent.width - 48 * win.s
                text: win.panelTitle
                color: colors.caption
                wrapMode: Text.WordWrap
                font.pixelSize: (win.panel === "favorites" ? 22 : 18) * win.s
            }
            ListView {
                id: panelList
                anchors { fill: parent; topMargin: 16 * win.s + (panelTitle.visible ? panelTitle.implicitHeight + 36 * win.s : 0); bottomMargin: 16 * win.s }
                clip: true
                model: win.menuOptions
                currentIndex: win.itemMenu
                highlightMoveDuration: 0
                boundsBehavior: Flickable.StopAtBounds
                delegate: Rectangle {
                    required property var modelData
                    required property int index
                    width: panelList.width; height: 50 * win.s
                    color: win.itemMenu === index ? colors.barColor : "transparent"
                    border { color: win.itemMenu === index ? colors.accent : "transparent"; width: 3 }
                    Text {
                        x: 24 * win.s; width: parent.width - x - detail.width - 40 * win.s
                        anchors.verticalCenter: parent.verticalCenter
                        text: parent.modelData.name; elide: Text.ElideRight
                        color: colors.caption; font.pixelSize: 18 * win.s
                    }
                    Text {
                        id: detail
                        anchors { right: parent.right; rightMargin: 24 * win.s; verticalCenter: parent.verticalCenter }
                        width: Math.min(implicitWidth, parent.width * 0.45); elide: Text.ElideRight
                        text: parent.modelData.detail ?? ""
                        color: colors.soft; font.pixelSize: 16 * win.s
                    }
                    MouseArea {
                        anchors.fill: parent; hoverEnabled: true
                        onEntered: win.itemMenu = parent.index
                        onClicked: win.choose(parent.index)
                    }
                }
            }
        }
    }
}
