// Main window of the shell. The content is drawn at 1280×720 (the mockup
// resolution) and scaled to the screen, keeping the aspect ratio.
import QtQuick
import QtQuick.Window
import QtQuick.Effects

Window {
    id: win
    objectName: "mainWindow"
    width: Theme.referenceWidth
    height: Theme.referenceHeight
    visible: true
    title: "Lobby"
    color: Theme.background

    // Current screen: firstBoot, lock, sleep, home, settings, user, gallery, game, placeholder or
    // test. "--screen=home" skips the lock. Decided only once, on opening: it cannot be a binding,
    // otherwise marking the first boot as done would switch the screen to the lock in the middle of
    // "Start", instead of going to Home.
    property string view: ""
    function initialScreen() {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--screen=")) return arg.slice(9)
        return User.firstBootDone ? "lock" : "firstBoot"
    }
    Component.onCompleted: {
        if (view === "") view = initialScreen()
        // BlueZ turns the adapter back on at boot; airplane mode wins.
        if (Settings.value("airplane")) Bluetooth.turnOn(false)
        // Games compositor (outside the tests). A separate file, so the test
        // QML does not depend on the QtWayland.Compositor module.
        if (Execution.compositorAvailable) {
            const c = Qt.createComponent("GamesCompositor.qml")
            if (c.status === Component.Ready)
                compositor = c.createObject(win, { win: win, layerItem: gameLayer })
            else
                console.warn("Games compositor unavailable:", c.errorString())
        }
    }
    property QtObject compositor: null
    // Development: "--open=<id>" opens a library game on start
    // ("--open=lblaunch-browser" opens the Browser).
    Timer {
        running: true; interval: 1000
        onTriggered: {
            for (const arg of Qt.application.arguments) {
                if (!arg.startsWith("--open=")) continue
                if (arg === "--open=lblaunch-browser") { win.openBrowser(""); continue }
                const i = Library.games.findIndex(j => j.id === arg.slice(7))
                if (i >= 0) win.openGame(i)
            }
        }
    }
    property bool quickMenuOpen: false
    // "Who will use the software?" (index of the game to open) and Software options (the
    // game).
    property int gameChoice: -1
    property var gameOptions: null
    // Section to open in Settings (e.g. the "+" of "Who will use").
    property string settingsSection: ""
    // Main's own dialog (close game): { text, okText, onConfirm }.
    property var dialog: null
    property string placeholderTitle: ""
    property bool openPower: false
    // Where the selection was on Home, to come back to the same place.
    property string homeSelection: ""
    property string tileHome: ""

    // The switch happens after the current action finishes being dispatched;
    // otherwise the new screen gets the same button (e.g. the A that unlocked
    // would confirm the shortcut restored on Home).
    function goTo(name) {
        openPower = false
        quickMenuOpen = false
        gameChoice = -1
        gameOptions = null
        Qt.callLater(() => { win.view = name })
    }

    // Automatic sleep mode: after the time chosen in Settings > Sleep mode
    // (default 10 min), the screen turns off. When woken with Home, it goes to
    // the lock (or straight to Home, if "Lock in sleep mode" is off). This way,
    // after unlocking, the lock only comes back through Power > Sleep mode or
    // through inactivity. "--sleep-after=<seconds>" changes the time (0 turns
    // it off), for testing.
    property int secondsUntilSleep: {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--sleep-after=")) return parseInt(arg.slice(14))
        return Settings.automaticSleep * 60
    }
    Timer {
        id: inactivity
        interval: Math.max(1, win.secondsUntilSleep) * 1000
        // With a game open it does not sleep on its own (the game may be played
        // only with a controller the shell does not see, or be a video).
        running: win.secondsUntilSleep > 0 && win.view !== "sleep" && win.view !== "firstBoot"
                 && win.view !== "" && !Execution.isRunning
        onTriggered: win.goTo("sleep")
    }

    // The Home button on any unlocked screen goes back to Home; on Home, with a
    // game open, goes back to the game. Holding opens the quick menu.
    Connections {
        target: Input
        function onActionFired(action) {
            if (action !== Input.Home && action !== Input.HomeHeld) return
            if (Keyboard.isOpen || Input.cardOpen || win.view === "sleep" || win.view === "firstBoot") return
            if (win.quickMenuOpen) { win.quickMenuOpen = false; return }
            if (action === Input.HomeHeld) {
                win.openPower = false
                win.dialog = null
                win.gameChoice = -1
                win.gameOptions = null
                win.quickMenuOpen = true
                return
            }
            if (win.view === "lock") return
            if (win.view === "home" && Execution.isRunning && win.dialog === null && win.gameChoice < 0
                    && win.gameOptions === null) win.goTo("game")
            else win.goTo("home")
        }
        function onActivity() { if (inactivity.running) inactivity.restart() }
    }

    // Emergency exit during development.
    Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }

    // Games and apps: their windows go here, at the real screen size (outside
    // the stage, which is scaled). Sits below the stage.
    Rectangle {
        id: gameLayer
        objectName: "gameLayer"
        anchors.fill: parent
        color: "black"
        visible: win.view === "game"
        // Until the game window shows up.
        Text {
            anchors.centerIn: parent
            visible: !win.compositor || win.compositor.currentSurface === null
            text: Execution.isRunning ? qsTr("Opening ") + Execution.activeName + "…" : ""
            color: "#EDEDF0"
            font.pixelSize: 28 * Math.min(win.width / Theme.referenceWidth, win.height / Theme.referenceHeight)
        }
    }
    onViewChanged: {
        if (view === "game" && compositor) Qt.callLater(compositor.focusGame)
        maybeConnectOnline()
    }
    Connections {
        target: win.compositor
        ignoreUnknownSignals: true
        function onNewSurface() { if (win.view === "game" && !win.quickMenuOpen) win.compositor.focusGame() }
    }
    onQuickMenuOpenChanged: if (!quickMenuOpen && view === "game" && compositor) Qt.callLater(compositor.focusGame)

    // Only the software in front gets the controller: with Lobby in front
    // (Home, menus, keyboard, password), the open software is suspended, as on
    // a console. Resumes right away; suspends only if Lobby stays in front for
    // 250 ms (on opening, the "game" screen arrives a little after the
    // process).
    readonly property bool shouldSuspend: Execution.isRunning && !Input.gameMode
    onShouldSuspendChanged: {
        if (shouldSuspend) suspensionDelay.restart()
        else { suspensionDelay.stop(); Execution.suspended = false }
    }
    Timer { id: suspensionDelay; interval: 250; onTriggered: Execution.suspended = win.shouldSuspend }

    // With the game in front, keyboard and mouse go to it.
    Binding {
        target: Input
        property: "gameMode"
        value: win.view === "game" && !win.quickMenuOpen && !Input.cardOpen && !Keyboard.isOpen
    }

    // The browser asks for text: the shell's virtual keyboard opens on top of
    // it.
    Connections {
        target: RemoteKeyboard
        function onCurrentRequest(question, caption, password) {
            remoteField.question = question || qsTr("Enter the text.")
            remoteField.caption = caption
            remoteField.password = password
            Keyboard.open(remoteField)
        }
    }
    QtObject {
        id: remoteField
        property string caption
        property string question
        property bool password
        property int max: 2048
        function apply(newOne) { RemoteKeyboard.reply(newOne) }
    }
    Connections {
        target: Keyboard
        // Closed without OK: the browser gets "cancelled".
        function onIsOpenChanged() {
            if (Keyboard.isOpen) return
            if (RemoteKeyboard.asking) RemoteKeyboard.cancel()
            if (win.view === "game" && win.compositor) Qt.callLater(win.compositor.focusGame)
        }
    }

    Connections {
        target: Performance
        function onFailed(message) { win.dialog = { caption: message, okText: "", onConfirmAction: null } }
    }
    Connections {
        target: Execution
        function onEnded() { if (win.view === "game") win.goTo("home") }
        function onFailed(message) {
            if (win.view === "game") win.goTo("home")
            win.dialog = { caption: message, okText: "", onConfirmAction: null }
        }
    }

    // Only one software open at a time. A on the tile: the open game comes
    // straight back; with another one open, first the screen to close the
    // software in use; then (or with nothing open) the question of who will use
    // it.
    function startGame(idx) {
        const game = Library.games[idx]
        if (!game) return
        if (game.id === Execution.activeId) { goTo("game"); return }
        switchTo(() => { gameChoice = idx })
    }
    function openGame(idx) {
        const game = Library.games[idx]
        if (!game) return
        switchTo(() => {
            if (!Execution.launch(game.id)) return
            // The game becomes the first tile (last used); the selection goes
            // with it.
            homeSelection = "tile0"
            tileHome = "tile0"
            goTo("game")
        })
    }
    // Browser (separate process): takes the game's place, like a software.
    function openBrowser(address) {
        if (Execution.activeId === "lblaunch-browser" && !address) { goTo("game"); return }
        switchTo(() => { if (Execution.startBrowser(address ?? "")) goTo("game") })
    }
    // Icon and color of the open software, for the dialogs.
    function activeSoftware() {
        if (Execution.activeId === "lblaunch-browser")
            return { icon: "qrc:/lblaunch/icons/browser.svg", colorValue: Theme.background }
        const game = Library.games.find(j => j.id === Execution.activeId)
        return { icon: game?.icon ?? "", colorValue: game?.colorValue ?? Theme.background }
    }
    // Opens right away or, with another software open, first shows the screen
    // to close the software in use: confirmed, closes and opens; cancelled,
    // nothing changes.
    function switchTo(open) {
        if (Execution.isRunning || waitClose.running) {
            if (waitClose.running) { waitClose.onCloseAction = open; return }
            askToClose(() => {
                waitClose.onCloseAction = open
                Execution.close()
                // Waits for the previous one to exit for good before opening
                // the new one.
                waitClose.start()
            })
        } else open()
    }
    function closeGame() { askToClose(() => Execution.close()) }
    function askToClose(onConfirmAction) {
        const isActive = activeSoftware()
        dialog = { caption: qsTr("Close the software in use?"), subtitle: qsTr("Unsaved data will be lost."),
                    okText: qsTr("Close"), image: isActive.icon, imageColor: isActive.colorValue,
                    onConfirmAction: onConfirmAction }
    }
    Timer {
        id: waitClose
        property var onCloseAction: null
        interval: 100; repeat: true
        onTriggered: if (!Execution.isRunning) { stop(); const f = onCloseAction; onCloseAction = null; if (f) f() }
    }

    Item {
        id: stage
        objectName: "stage"
        width: Theme.referenceWidth
        height: Theme.referenceHeight
        anchors.centerIn: parent
        scale: Math.min(win.width / width, win.height / height)
        // In the game, the stage only shows for what sits on top of it.
        visible: win.view !== "game" || win.quickMenuOpen || win.dialog !== null
                 || Input.cardOpen || Keyboard.isOpen

        Loader {
            id: loader
            objectName: "loader"
            anchors.fill: parent
            active: win.view !== "game"
            // Blurred Home below "Who will use" and the Options.
            layer.enabled: win.gameChoice >= 0 || win.gameOptions !== null
            layer.effect: MultiEffect { blurEnabled: true; blur: 0.7; blurMax: 40; brightness: -0.15 }
            sourceComponent: ({
                firstBoot: firstBootScreen, lock: lockScreen, sleep: sleepScreen, home: homeScreen, placeholder: temporaryScreen, test: testScreen,
                settings: settingsScreen, gallery: galleryScreen, user: userScreen, controllers: controllersScreen, news: newsScreen,
                cartridges: cartridgesScreen
            })[win.view] ?? homeScreen
        }

        // Polkit password request, on top of everything (except the keyboard).
        Loader {
            anchors.fill: parent
            active: PolkitAgent.asking
            z: 9
            sourceComponent: PasswordCard {
                id: polkitCard
                message: PolkitAgent.message
                instruction: PolkitAgent.user === "root" ? qsTr("Type the root password.")
                                                           : qsTr("Type the password for ") + PolkitAgent.user + "."
                checking: PolkitAgent.checking
                onSent: (password) => PolkitAgent.reply(password)
                onCancelled: PolkitAgent.cancel()
                Connections { target: PolkitAgent; function onWrongPassword() { polkitCard.missed() } }
            }
        }

        Loader {
            anchors.fill: parent
            active: Keyboard.isOpen
            z: 10
            sourceComponent: VirtualKeyboard {}
        }

        Loader {
            anchors.fill: parent
            active: win.quickMenuOpen
            z: 8
            sourceComponent: QuickMenu {
                onClose: win.quickMenuOpen = false
                onSleepMode: win.goTo("sleep")
            }
        }
        Loader {
            anchors.fill: parent
            active: win.gameChoice >= 0
            z: 6
            sourceComponent: ChooseUser {
                onChosen: { const i = win.gameChoice; win.gameChoice = -1; win.openGame(i) }
                onClose: win.gameChoice = -1
                onAddUser: { win.settingsSection = "users"; win.goTo("settings") }
            }
        }
        Loader {
            anchors.fill: parent
            active: win.gameOptions !== null
            z: 6
            sourceComponent: GameOptions {
                game: win.gameOptions
                onClose: win.gameOptions = null
                onNotify: (caption) => win.dialog = { caption: caption, okText: "", onConfirmAction: null }
            }
        }
        Loader {
            anchors.fill: parent
            active: win.dialog !== null
            z: 7
            sourceComponent: ConfirmationDialog {
                caption: win.dialog.caption
                okText: win.dialog.okText
                subtitle: win.dialog.subtitle ?? ""
                image: win.dialog.image ?? ""
                imageColor: win.dialog.imageColor ?? "transparent"
                focusOnOk: win.dialog.focusOnOk ?? false
                onOk: { const f = win.dialog.onConfirmAction; win.dialog = null; if (f) f() }
                onCancel: win.dialog = null
            }
        }

        Loader {
            anchors.fill: parent
            active: win.openPower
            sourceComponent: PowerDialog {
                onClose: win.openPower = false
                onSleepMode: win.goTo("sleep")
            }
        }
    }

    Component {
        id: lockScreen
        LockScreen {
            onUnlocked: win.goTo("home")
            onOpenFeatured: win.goTo("news")
        }
    }
    Component {
        id: firstBootScreen
        FirstBootScreen { onDone: win.goTo("home") }
    }
    Component {
        id: sleepScreen
        SleepScreen { onWake: win.goTo(Settings.blockInSleep ? "lock" : "home") }
    }
    Component {
        id: homeScreen
        HomeScreen {
            isActive: !Input.cardOpen && !win.openPower && !win.quickMenuOpen && win.dialog === null
                   && win.gameChoice < 0 && win.gameOptions === null
            initialSelection: win.homeSelection
            tileSelection: win.tileHome
            onSelectionMoved: (name) => {
                win.homeSelection = name
                if (name.startsWith("tile")) win.tileHome = name
            }
            onOpenShortcut: (id, name) => {
                if (id === "power") { win.openPower = true; return }
                if (id === "settings") { win.goTo("settings"); return }
                if (id === "browser") { win.openBrowser(""); return }
                if (["gallery", "controllers", "news", "cartridges"].indexOf(id) >= 0) { win.goTo(id); return }
                win.placeholderTitle = name
                win.goTo("placeholder")
            }
            onStartGame: (idx) => win.startGame(idx)
            onCloseGame: win.closeGame()
            onOpenOptions: (idx) => win.gameOptions = Library.games[idx] ?? null
            onOpenUser: win.goTo("user")
        }
    }
    Component {
        id: temporaryScreen
        PlaceholderScreen {
            title: win.placeholderTitle
            onBack: win.goTo("home")
        }
    }
    Component { id: testScreen; TestScreen {} }
    Component { id: galleryScreen; GalleryScreen { onBack: win.goTo("home") } }
    Component {
        id: cartridgesScreen
        CartridgesScreen {
            isActive: !Input.cardOpen && !win.quickMenuOpen && win.dialog === null && win.gameChoice < 0 && win.gameOptions === null
            onBack: win.goTo("home")
            onStartGame: (idx) => win.startGame(idx)
            onOpenOptions: (idx) => win.gameOptions = Library.games[idx] ?? null
        }
    }
    Component {
        id: newsScreen
        NewsScreen {
            onBack: win.goTo("home")
            onOpenAddress: (address) => win.openBrowser(address)
        }
    }
    Component {
        id: controllersScreen
        ControllersScreen { onBack: win.goTo("home") }
    }
    Component {
        id: userScreen
        UserScreen { onBack: win.goTo("home") }
    }
    Component {
        id: settingsScreen
        SettingsScreen {
            initialSection: win.settingsSection
            Component.onCompleted: win.settingsSection = ""
            onBack: win.goTo("home")
            onTestInput: win.goTo("test")
        }
    }

    // Software brightness (monitor without a controllable backlight): veil on
    // top of everything, game included. Does not take clicks.
    Rectangle {
        objectName: "brightnessVeil"
        anchors.fill: parent
        z: 100
        color: "black"
        opacity: Brightness.veil
        visible: opacity > 0 && !win.capturing
    }

    // --- Online service
    // ------------------------------------------------------- The online
    // service connects on its own, without a password, from the first arrival
    // on Home (and again whenever termchatd comes back locked).
    property bool onlineUnlocked: false
    Binding { target: Input; property: "cardOpen"; value: PolkitAgent.asking }
    function maybeConnectOnline() {
        if (view === "home") onlineUnlocked = true
        if (onlineUnlocked && Social.currentState === "locked") Social.connectTo()
    }
    Connections {
        target: Social
        function onCurrentStateChanged() { win.maybeConnectOnline() }
        function onInputRequested() { if (Social.currentState === "locked") Social.connectTo() }
    }

    // --- Screenshot
    // ----------------------------------------------------------- Controller
    // capture button, View + LB or Print Screen, on any screen (also in the
    // game). The picture is of the composited screen, without the brightness
    // veil.
    property bool capturing: false
    function capture() {
        if (view === "sleep" || Captures.saving) return
        capturing = true
        Captures.capture(win, view === "game" ? Execution.activeId : "")
        capturing = false
    }
    // Holding capture: last 30 s as video (Videos). Without recording running
    // (nothing open, option off or no wf-recorder), takes a picture.
    function recordVideo() {
        if (view === "sleep") return
        if (Recording.saving) return
        if (!Recording.recording || !Recording.saveClip(Execution.activeId)) win.capture()
    }
    Binding {
        target: Recording
        property: "isOn"
        value: Execution.isRunning && Settings.value("capture/recordVideo", Settings.revision)
    }
    Connections {
        target: Input
        function onActionFired(action) {
            if (action === Input.Capture) win.capture()
            else if (action === Input.CaptureHeld) win.recordVideo()
        }
    }
    Connections {
        target: Recording
        function onSaved(file, thumbnail) { captureToast.show(thumbnail, qsTr("Video of the last 30 seconds saved to Videos.")) }
        function onFailed(message) { captureToast.show("", message) }
    }
    Connections {
        target: Captures
        function onSaved(file) { captureToast.show(file, qsTr("Screenshot saved to Pictures.")) }
        function onFailed(message) { captureToast.show("", message) }
    }
    Connections {
        target: SystemState
        function onPowerFailed(message) { captureToast.show("", message) }
    }
    // Quick notice in the corner, on top of everything (at the stage size).
    Item {
        width: Theme.referenceWidth
        height: Theme.referenceHeight
        anchors.centerIn: parent
        scale: stage.scale
        z: 90
        Rectangle {
            id: captureToast
            objectName: "captureToast"
            property string file: ""
            property string caption: ""
            function show(a, t) { file = a; caption = t; visible = true; opacity = 1; hide.restart() }
            x: 28; y: parent.height - height - 84
            width: noticeRow.width + 28; height: 92
            radius: 8
            color: Theme.card
            border { color: Theme.line; width: 1 }
            visible: false
            Behavior on opacity { NumberAnimation { duration: 250 } }
            onOpacityChanged: if (opacity === 0) visible = false
            Timer { id: hide; interval: 3000; onTriggered: captureToast.opacity = 0 }
            Row {
                id: noticeRow
                x: 14; anchors.verticalCenter: parent.verticalCenter
                spacing: 14
                Image {
                    visible: captureToast.file !== ""
                    width: 113; height: 64
                    sourceSize: Qt.size(226, 128)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    cache: false
                    source: captureToast.file !== "" ? "file://" + captureToast.file : ""
                }
                Text {
                    objectName: "captureNoticeText"
                    anchors.verticalCenter: parent.verticalCenter
                    text: captureToast.caption
                    color: Theme.text
                    font.pixelSize: 17
                }
            }
        }
    }

    // Confirm button position forced in Settings > Controllers.
    Binding {
        target: Input
        property: "forcedLayout"
        value: Settings.value("controllers/layout", Settings.revision)
    }
}
