// Janela principal do shell. O conteúdo é desenhado em 1280×720 (resolução
// do mockup) e escalado para a tela, mantendo a proporção.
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

    // Tela atual: primeiroBoot, bloqueio, repouso, home, configuracoes, usuario, galeria, jogo, provisoria ou teste. "--tela=home" pula o bloqueio.
    // Decidida uma vez só, na abertura: não pode ser binding, senão marcar o
    // primeiro boot como concluído trocaria a tela para o bloqueio no meio do
    // "Começar", em vez de ir para a Home.
    property string view: ""
    function initialScreen() {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--screen=")) return arg.slice(9)
        return User.firstBootDone ? "lock" : "firstBoot"
    }
    Component.onCompleted: {
        if (view === "") view = initialScreen()
        // O BlueZ religa o adaptador no boot; o modo avião manda.
        if (Settings.value("airplane")) Bluetooth.turnOn(false)
        // Compositor dos jogos (fora dos testes). Arquivo à parte, para o
        // QML dos testes não depender do módulo QtWayland.Compositor.
        if (Execution.compositorAvailable) {
            const c = Qt.createComponent("GamesCompositor.qml")
            if (c.status === Component.Ready)
                compositor = c.createObject(win, { win: win, layerItem: gameLayer })
            else
                console.warn("Games compositor unavailable:", c.errorString())
        }
    }
    property QtObject compositor: null
    // Desenvolvimento: "--abrir=<id>" abre um jogo da biblioteca ao iniciar
    // ("--abrir=lblaunch-browser" abre o Navegador).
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
    // "Quem vai usar o software?" (índice do jogo a abrir) e Opções do software (o jogo).
    property int gameChoice: -1
    property var gameOptions: null
    // Seção para abrir nas Configurações (ex.: o "+" do "Quem vai usar").
    property string settingsSection: ""
    // Diálogo do próprio Main (fechar jogo): { texto, textoOk, aoConfirmar }.
    property var dialog: null
    property string placeholderTitle: ""
    property bool openPower: false
    // Onde a seleção estava na Home, para voltar ao mesmo lugar.
    property string homeSelection: ""
    property string tileHome: ""

    // A troca acontece depois que a ação atual termina de ser distribuída;
    // senão a tela nova recebe o mesmo botão (ex.: o A que desbloqueou
    // confirmaria o atalho restaurado na Home).
    function goTo(name) {
        openPower = false
        quickMenuOpen = false
        gameChoice = -1
        gameOptions = null
        Qt.callLater(() => { win.view = name })
    }

    // Modo repouso automático: depois do tempo escolhido em Configurações >
    // Modo repouso (padrão 10 min), a tela apaga. Ao acordar com o Home, vai
    // para o bloqueio (ou direto para a Home, se "Bloquear no modo repouso"
    // estiver desligado). Assim, depois de desbloquear, o bloqueio só volta
    // por Energia > Modo repouso ou por inatividade.
    // "--repouso-apos=<segundos>" muda o tempo (0 desliga), para testes.
    property int secondsUntilSleep: {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--sleep-after=")) return parseInt(arg.slice(14))
        return Settings.automaticSleep * 60
    }
    Timer {
        id: inactivity
        interval: Math.max(1, win.secondsUntilSleep) * 1000
        // Com um jogo aberto não entra em repouso sozinho (o jogo pode estar
        // sendo jogado só com um controle que o shell não vê, ou num vídeo).
        running: win.secondsUntilSleep > 0 && win.view !== "sleep" && win.view !== "firstBoot"
                 && win.view !== "" && !Execution.isRunning
        onTriggered: win.goTo("sleep")
    }

    // Botão Home de qualquer tela desbloqueada volta para a Home; na Home,
    // com um jogo aberto, volta para o jogo. Segurar abre o menu rápido.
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

    // Saída de emergência durante o desenvolvimento.
    Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }

    // Jogos e apps: as janelas deles entram aqui, no tamanho real da tela
    // (fora do palco, que é escalado). Fica por baixo do palco.
    Rectangle {
        id: gameLayer
        objectName: "gameLayer"
        anchors.fill: parent
        color: "black"
        visible: win.view === "game"
        // Até a janela do jogo aparecer.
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

    // Só o software na frente recebe o controle: com o Lobby na frente (Home,
    // menus, teclado, senha), o software aberto fica suspenso, como no console.
    // Retoma na hora; suspende só se o Lobby continuar na frente por 250 ms
    // (ao abrir, a tela "jogo" chega um pouco depois do processo).
    readonly property bool shouldSuspend: Execution.isRunning && !Input.gameMode
    onShouldSuspendChanged: {
        if (shouldSuspend) suspensionDelay.restart()
        else { suspensionDelay.stop(); Execution.suspended = false }
    }
    Timer { id: suspensionDelay; interval: 250; onTriggered: Execution.suspended = win.shouldSuspend }

    // Com o jogo na frente, teclado e mouse vão para ele.
    Binding {
        target: Input
        property: "gameMode"
        value: win.view === "game" && !win.quickMenuOpen && !Input.cardOpen && !Keyboard.isOpen
    }

    // O navegador pede texto: o teclado virtual do shell abre por cima dele.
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
        // Fechou sem OK: o navegador recebe "cancelado".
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

    // Só um software aberto por vez. A no tile: o jogo aberto volta direto;
    // com outro aberto, primeiro a tela de fechar o software em uso; depois
    // (ou sem nada aberto) a pergunta de quem vai usar.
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
            // O jogo vira o primeiro tile (último usado); a seleção vai junto.
            homeSelection = "tile0"
            tileHome = "tile0"
            goTo("game")
        })
    }
    // Navegador (processo à parte): ocupa o lugar do jogo, como um software.
    function openBrowser(address) {
        if (Execution.activeId === "lblaunch-browser" && !address) { goTo("game"); return }
        switchTo(() => { if (Execution.startBrowser(address ?? "")) goTo("game") })
    }
    // Ícone e cor do software aberto, para os diálogos.
    function activeSoftware() {
        if (Execution.activeId === "lblaunch-browser")
            return { icon: "qrc:/lblaunch/icons/browser.svg", colorValue: Theme.background }
        const game = Library.games.find(j => j.id === Execution.activeId)
        return { icon: game?.icon ?? "", colorValue: game?.colorValue ?? Theme.background }
    }
    // Abre na hora ou, com outro software aberto, mostra antes a tela de
    // fechar o software em uso: confirmou, fecha e abre; cancelou, nada muda.
    function switchTo(open) {
        if (Execution.isRunning || waitClose.running) {
            if (waitClose.running) { waitClose.onCloseAction = open; return }
            askToClose(() => {
                waitClose.onCloseAction = open
                Execution.close()
                // Espera o anterior sair de vez antes de abrir o novo.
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
        // No jogo, o palco só aparece para o que fica por cima dele.
        visible: win.view !== "game" || win.quickMenuOpen || win.dialog !== null
                 || Input.cardOpen || Keyboard.isOpen

        Loader {
            id: loader
            objectName: "loader"
            anchors.fill: parent
            active: win.view !== "game"
            // Home desfocada por baixo do "Quem vai usar" e das Opções.
            layer.enabled: win.gameChoice >= 0 || win.gameOptions !== null
            layer.effect: MultiEffect { blurEnabled: true; blur: 0.7; blurMax: 40; brightness: -0.15 }
            sourceComponent: ({
                firstBoot: firstBootScreen, lock: lockScreen, sleep: sleepScreen, home: homeScreen, placeholder: temporaryScreen, test: testScreen,
                settings: settingsScreen, gallery: galleryScreen, user: userScreen, controllers: controllersScreen, news: newsScreen,
                cartridges: cartridgesScreen
            })[win.view] ?? homeScreen
        }

        // Pedido de senha do polkit, por cima de tudo (menos do teclado).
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

    // Brilho por software (monitor sem luz de fundo controlável): véu por
    // cima de tudo, inclusive do jogo. Não recebe cliques.
    Rectangle {
        objectName: "brightnessVeil"
        anchors.fill: parent
        z: 100
        color: "black"
        opacity: Brightness.veil
        visible: opacity > 0 && !win.capturing
    }

    // --- Serviço online ------------------------------------------------------
    // O Serviço online conecta sozinho, sem senha, a partir da primeira
    // chegada na Home (e de novo sempre que o termchatd voltar trancado).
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

    // --- Captura de tela -----------------------------------------------------
    // Botão de captura do controle, View + LB ou Print Screen, em qualquer
    // tela (também no jogo). A foto é da tela composta, sem o véu do brilho.
    property bool capturing: false
    function capture() {
        if (view === "sleep" || Captures.saving) return
        capturing = true
        Captures.capture(win, view === "game" ? Execution.activeId : "")
        capturing = false
    }
    // Segurar a captura: últimos 30 s em vídeo (Vídeos). Sem gravação
    // rodando (nada aberto, opção desligada ou sem wf-recorder), tira foto.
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
    // Aviso rápido no canto, por cima de tudo (no tamanho do palco).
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

    // Posição do botão de confirmar forçada em Configurações > Controles.
    Binding {
        target: Input
        property: "forcedLayout"
        value: Settings.value("controllers/layout", Settings.revision)
    }
}
