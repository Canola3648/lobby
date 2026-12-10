// Browser window: address bar at the top, page in the middle and hints at the
// bottom. With a controller: on-screen cursor (left stick or D-pad), confirm
// clicks, back (or L) goes back a page, R goes forward, the right stick
// scrolls, the top button opens the address, the left button reloads, + opens
// the menu (favorites, ad blocking, clear data). Text fields on the page use
// the shell's virtual keyboard. Keyboard: Alt+←/→, F5, Ctrl+L, Ctrl+D
// (favorite) and Esc.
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
    // Panel over the page: "" (none), "menu", "favorites" or "clear".
    property string panel: ""
    readonly property bool menuOpen: panel !== ""
    property int itemMenu: 0
    readonly property bool onStartPage: page.url.toString().startsWith("qrc:")
    readonly property bool favorite: !onStartPage && favorites.list && favorites.has(page.url.toString())
    // Page field waiting for the text from the shell keyboard.
    property bool editingField: false
    property bool sendAfter: false
    // Scale: the interface was designed for 1280×720.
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

    // Zoom: pages are shown as on a 1280×720 screen (150% on Full HD), to read
    // from a distance; the menu zooms in or out from there.
    property real zoomScale: 1.0
    readonly property real zoom: Math.max(0.5, Math.min(4, Math.max(1, win.s) * zoomScale))
    function applyZoom() { if (Math.abs(page.zoomFactor - zoom) > 0.001) page.zoomFactor = zoom }
    onZoomChanged: applyZoom()

    // Short notice in the corner (downloads, favorites).
    function notify(caption) { notice.caption = caption; notice.visible = true; noticeEnd.restart() }
    Component.onCompleted: if (initialNotice) notify(initialNotice)

    function openPanel(name) { itemMenu = 0; panel = name }
    function toggleFavorite() {
        if (onStartPage) return
        const address = page.url.toString()
        if (favorites.has(address)) { favorites.remove(address); notify(qsTr("Removed from favorites.")) }
        else { favorites.add(page.title, address); notify(qsTr("Added to favorites.")) }
    }

    // --- Ad blocking --------------------------------------------------------------
    // Network requests are filtered in C++ (Blocker); here only the CSS that hides
    // the ad slots: the general one goes into every page (profile script) and the
    // per-site one when the page finishes loading.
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

    // Favorites on the start page (a list of links the cursor can reach).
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
        // "example.com" or "example.com/path" without spaces: an address; anything else: a
        // search.
        if (!/\s/.test(t) && /^[^\/]+\.[a-z]{2,}(\/.*)?$/i.test(t)) return "https://" + t
        return "https://duckduckgo.com/?q=" + encodeURIComponent(t)
    }
    function open(caption) { const e = address(String(caption)); if (e) page.url = e }
    function openAddress() {
        editingField = false
        if (!shellKeyboard.request(qsTr("Enter an address or search."), page.url.toString().startsWith("qrc:") ? "" : page.url.toString(), false))
            addressBar.forceActiveFocus()
    }
    // After a controller click: if it landed on a text field, ask the shell for the text.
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

    // Items of the open panel: { name, detail, action, remove }.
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
                                      action: () => page.url = f.address, remove: () => favorites.remove(f.address) }))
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
        if (!o || !o.remove) return
        o.remove()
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
                // Back: from favorites and "clear" it returns to the menu; from the
                // menu, it closes.
                if (name === "back") win.panel === "menu" ? win.panel = "" : win.openPanel("menu")
                else if (name === "plus") win.panel = ""
                else if (name === "above") win.itemMenu = Math.max(0, win.itemMenu - 1)
                else if (name === "below") win.itemMenu = Math.min(win.menuOptions.length - 1, win.itemMenu + 1)
                else if (name === "confirm") win.choose(win.itemMenu)
                else if (name === "left" && win.panel === "favorites") win.removeItem(win.itemMenu)
                return
            }
            // Full-screen video: back leaves full screen.
            if (name === "back" && page.isFullScreen) { page.triggerWebAction(WebEngineView.ExitFullScreen); return }
            if (name === "back" || name === "l") { if (page.canGoBack) page.goBack() }
            else if (name === "r") { if (page.canGoForward) page.goForward() }
            else if (name === "up") win.openAddress()
            else if (name === "left") page.reload()
            else if (name === "plus") win.openPanel("menu")
        }
    }
    // Physical keyboard.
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
        objectName: "profile" // main turns the ad blocker on here
        storageName: "lblaunch"
        // Explicit paths: "Clear browsing data" deletes these folders.
        persistentStoragePath: navigationData.dataFolder
        cachePath: navigationData.cacheFolder
        httpAcceptLanguage: "pt-BR,pt;q=0.9,en;q=0.6"
        // Downloads go to the Downloads folder (XDG), which is the profile
        // default.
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

    // --- Address bar
    // --------------------------------------------------------------
    Rectangle {
        id: barColor
        // Hidden during full-screen video.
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
        // Star: adds to or removes from favorites (mouse; with a controller,
        // through the menu).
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
        // New windows (target=_blank) open in the same tab.
        onNewWindowRequested: (currentRequest) => page.url = currentRequest.requestedUrl
        // Chromium stores the zoom per site: the browser's zoom applies to all
        // of them.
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

    // --- Controller cursor --------------------------------------------------------
    // Centered on the click point; dark outline so it shows on light pages.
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

    // --- Panel: menu (+), favorites and clear confirmation ------------------------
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
            MouseArea { anchors.fill: parent } // clicking the frame does not close it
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
