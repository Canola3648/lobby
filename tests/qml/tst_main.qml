// Fase 0: a janela principal abre em 1280×720 com o fundo do tema.
import QtQuick
import QtTest
import Lobby.Shell

TestCase {
    name: "JanelaPrincipal"

    function initTestCase() { User.firstBootDone = true; Settings.restoreDefaults() }

    Component {
        id: mainComponent
        Main {}
    }

    function test_sizeAndBackground() {
        const win = createTemporaryObject(mainComponent, null)
        verify(win, "a janela principal deve ser criada")
        compare(win.width, 1280)
        compare(win.height, 720)
        compare(win.color, Qt.color("#2B2B2F"))
        compare(win.title, "Lobby")
    }

    function test_sleepHomeLockFlow() {
        const win = createTemporaryObject(mainComponent, null)
        tryCompare(win, "view", "lock")
        Input.trigger(Input.Confirm)
        for (let i = 0; i < 3; ++i) Input.trigger(Input.Confirm)
        tryCompare(win, "view", "home")
        // Energia > Modo repouso volta para o bloqueio.
        const home = findChild(win.contentItem, "homeScreen")
        verify(home)
        home.openShortcut("power", "Energia")
        verify(win.openPower)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "sleep")
        verify(!win.openPower)
        // Só o botão Home acorda; qualquer outro botão ou o mouse não.
        Input.trigger(Input.Confirm)
        Input.trigger(Input.Back)
        mouseMove(win.contentItem, 100, 100)
        mouseMove(win.contentItem, 300, 200)
        wait(50)
        compare(win.view, "sleep")
        Input.trigger(Input.Home)
        tryCompare(win, "view", "lock")
    }

    // Energia > Desligar e Reiniciar pedem ao logind (nos testes só anota).
    function test_powerOffAndRestart() {
        const win = createTemporaryObject(mainComponent, null)
        tryCompare(win, "view", "lock")
        for (let i = 0; i < 4; ++i) Input.trigger(Input.Confirm)
        tryCompare(win, "view", "home")
        const home = findChild(win.contentItem, "homeScreen")
        home.openShortcut("power", "Energia")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Down)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName.startsWith("option_") && FocusEngine.current.objectName !== "option_sleep")
        // Desligar fica embaixo de Modo repouso (direita); Reiniciar à esquerda.
        if (FocusEngine.current.objectName !== "option_powerOff") Input.trigger(Input.Right)
        compare(FocusEngine.current.objectName, "option_powerOff")
        Input.trigger(Input.Confirm)
        compare(SystemState.lastPower(), "PowerOff")
        tryVerify(() => !win.openPower)
        home.openShortcut("power", "Energia")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Down)
        Input.trigger(Input.Left)
        compare(FocusEngine.current.objectName, "option_restart")
        Input.trigger(Input.Confirm)
        compare(SystemState.lastPower(), "Reboot")
    }

    // "Começar" no fim do primeiro boot vai direto para a Home, não para o bloqueio.
    function test_firstBootGoesToHome() {
        User.firstBootDone = false
        const win = createTemporaryObject(mainComponent, null)
        tryCompare(win, "view", "firstBoot")
        const pb = findChild(win.contentItem, "firstBootScreen")
        verify(pb)
        pb.finish()
        verify(User.firstBootDone)
        wait(50)
        compare(win.view, "home")
    }

    function test_placeholderShortcutAndBack() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        findChild(win.contentItem, "homeScreen").openShortcut("shop", "Loja")
        tryCompare(win, "view", "placeholder")
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
        win.view = "placeholder"
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
    }

    function test_backToWhereExited() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        for (let i = 0; i < 2; ++i) Input.trigger(Input.Right) // Jogo 3
        Input.trigger(Input.Down)
        verify(FocusEngine.current.objectName.startsWith("shortcut_"))
        while (FocusEngine.current.objectName !== "shortcut_shop")
            Input.trigger(Input.Left)
        const shortcut = FocusEngine.current.objectName
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "placeholder")
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
        compare(FocusEngine.current.objectName, shortcut)
        // Subir ainda cai no jogo de onde desceu.
        Input.trigger(Input.Up)
        compare(FocusEngine.current.objectName, "tile2")
        // Perfil: volta selecionado no ícone do usuário.
        Input.trigger(Input.Up)
        compare(FocusEngine.current.objectName, "user")
        Input.trigger(Input.Confirm)
        tryVerify(() => win.view !== "home")
        wait(50)
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
        compare(FocusEngine.current.objectName, "user")
        Input.trigger(Input.Down)
        compare(FocusEngine.current.objectName, "tile2")
    }

    function test_backOnHomeDoesNotLock() {
        const win = createTemporaryObject(mainComponent, null)
        Input.trigger(Input.Confirm)
        for (let i = 0; i < 3; ++i) Input.trigger(Input.Confirm)
        tryCompare(win, "view", "home")
        for (let i = 0; i < 4; ++i) { Input.trigger(Input.Back); wait(20); compare(win.view, "home") }
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        mouseClick(win.contentItem, 640, 360, Qt.RightButton)
        tryCompare(win, "view", "home")
    }

    function test_sleepByInactivity() {
        const win = createTemporaryObject(mainComponent, null, { view: "home", secondsUntilSleep: 1 })
        wait(600)
        Input.trigger(Input.Right) // atividade reinicia a contagem
        wait(600)
        tryCompare(win, "view", "home")
        tryCompare(win, "view", "sleep", 2000)
        Input.trigger(Input.Home)
        tryCompare(win, "view", "lock")
    }

    function test_sleepClosesDialog() {
        const win = createTemporaryObject(mainComponent, null, { view: "home" })
        const home = findChild(win.contentItem, "homeScreen")
        FocusEngine.select(findChild(home, "shortcut_power"))
        Input.trigger(Input.Confirm)
        verify(win.openPower)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Confirm)
        verify(!win.openPower)
        tryCompare(win, "view", "sleep")
        Input.trigger(Input.Home)
        tryCompare(win, "view", "lock")
        Input.trigger(Input.Confirm)
        for (let i = 0; i < 3; ++i) Input.trigger(Input.Confirm)
        wait(50)
        tryCompare(win, "view", "home")
        verify(!win.openPower)
        compare(FocusEngine.current.objectName, "shortcut_power")
    }

    // A no tile de um jogo fechado pergunta quem vai usar; A no cartão abre.
    function openByTile(win) {
        Input.trigger(Input.Confirm)
        verify(win.gameChoice >= 0)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "userCard")
        Input.trigger(Input.Confirm)
    }

    // Segurar o Home abre o menu rápido; Home ou B fecham.
    function test_quickMenu() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        wait(30)
        Input.trigger(Input.HomeHeld)
        verify(win.quickMenuOpen)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "quick_sleep")
        verify(findChild(win.contentItem, "quickMenuTime").text !== "")
        Input.trigger(Input.Home)
        verify(!win.quickMenuOpen)
        wait(30)
        compare(win.view, "home")
        Input.trigger(Input.HomeHeld)
        verify(win.quickMenuOpen)
        Input.trigger(Input.Back)
        verify(!win.quickMenuOpen)
        Input.trigger(Input.HomeHeld)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "quick_sleep")
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "sleep")
        verify(!win.quickMenuOpen)
    }

    // Critério da fase 5: abrir pela Home, voltar com Home e retomar.
    function test_gameByHome() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => Library.games.length > 0)
        compare(Library.games[0].name, "Jogo de teste")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        compare(findChild(win.contentItem, "gameName").text, "Jogo de teste")
        openByTile(win)
        verify(Execution.isRunning)
        tryCompare(win, "view", "game")
        verify(Input.gameMode)
        verify(findChild(win.contentItem, "gameLayer").visible)
        verify(!findChild(win.contentItem, "stage").visible)
        // Home: volta para a Home com o jogo aberto no primeiro tile.
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        verify(!Input.gameMode)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        verify(FocusEngine.current.isRunning)
        // Home de novo (ou A no tile) retoma.
        Input.trigger(Input.Home)
        tryCompare(win, "view", "game")
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "game")
        // Menu rápido por cima do jogo: o shell volta a ouvir os botões.
        Input.trigger(Input.HomeHeld)
        verify(win.quickMenuOpen)
        verify(!Input.gameMode)
        verify(findChild(win.contentItem, "stage").visible)
        Input.trigger(Input.Back)
        verify(Input.gameMode)
        // X fecha, com confirmação.
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        verify(findChild(win.contentItem, "markRunning").visible)
        Input.trigger(Input.ActionX)
        verify(win.dialog !== null)
        const dialog = findChild(win.contentItem, "confirmationDialog")
        verify(dialog)
        compare(findChild(dialog, "subtitle").text, "Os dados não salvos serão perdidos.")
        dialog.ok()
        tryVerify(() => !Execution.isRunning, 3000)
        compare(win.view, "home")
    }

    // Fechar pela Home usando só o controle: X, ir até "Fechar" e A.
    function test_closeGameByController() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        openByTile(win)
        tryCompare(win, "view", "game")
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.ActionX)
        // O foco começa em "Cancelar" (pedido do usuário): vai para "Fechar" e confirma.
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "cancelButton")
        Input.trigger(Input.Right)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "okButton")
        Input.trigger(Input.Confirm)
        verify(win.dialog === null)
        tryVerify(() => !Execution.isRunning, 3000)
        wait(50)
        compare(win.view, "home")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        verify(!FocusEngine.current.isRunning)
    }

    // O jogo saiu sozinho: volta para a Home.
    function test_gameEndsReturnsHome() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        openByTile(win)
        tryCompare(win, "view", "game")
        Execution.close()
        tryCompare(win, "view", "home", 3000)
        verify(!Input.gameMode)
    }

    // B no "Quem vai usar" volta para a Home sem abrir nada; "+" leva a Usuários.
    function test_chooseUser() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.Confirm)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "userCard")
        Input.trigger(Input.Back)
        compare(win.gameChoice, -1)
        verify(!Execution.isRunning)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.Confirm)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "userCard")
        Input.trigger(Input.Right)
        compare(FocusEngine.current.objectName, "addUser")
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "settings")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "section_users")
        verify(!Execution.isRunning)
    }

    // + num jogo abre as Opções do software; B fecha e volta ao tile.
    function test_gameOptions() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.Plus)
        verify(win.gameOptions !== null)
        const options = findChild(win.contentItem, "gameOptions")
        verify(options)
        compare(findChild(options, "optionsName").text, "Jogo de teste")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "category_info")
        tryVerify(() => !options.loading, 5000)
        compare(options.details.command, "sleep 60")
        Input.trigger(Input.Down)
        Input.trigger(Input.Down)
        compare(options.category, "manage")
        Input.trigger(Input.Right)
        // Sem gamescope instalado a linha dele fica desativada e é pulada.
        compare(FocusEngine.current.objectName, Library.gamescopeInstalled() ? "option_gamescope" : "option_delete")
        Input.trigger(Input.Back)  // volta para a categoria
        compare(FocusEngine.current.objectName, "category_manage")
        Input.trigger(Input.Back)  // fecha
        verify(win.gameOptions === null)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        // Em espaço vazio, + não abre nada.
        Input.trigger(Input.Right)
        Input.trigger(Input.Plus)
        verify(win.gameOptions === null)
    }

    // Sem luz de fundo (testes, monitor): brilho por software com véu.
    function test_brightnessBySoftware() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        verify(Brightness.bySoftware)
        const veil = findChild(win.contentItem, "brightnessVeil")
        compare(Brightness.value, 100)
        verify(!veil.visible)
        Brightness.set(50)
        compare(Brightness.value, 50)
        verify(veil.visible && veil.opacity > 0.2)
        Brightness.set(0)
        compare(Brightness.value, 20)   // nunca apaga de vez
        Brightness.set(100)
        verify(!veil.visible)
    }

    // Captura: salva o PNG e mostra o aviso no canto.
    function test_capture() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "saved" }', win.contentItem)
        spy.target = Captures
        Brightness.set(50)   // o véu do brilho não entra na foto
        Input.trigger(Input.Capture)
        spy.wait(3000)
        const file = spy.signalArguments[0][0]
        verify(file.endsWith(".png"))
        verify(file.indexOf("/screenshots/Lobby_") >= 0)
        const notice = findChild(win.contentItem, "captureToast")
        verify(notice.visible)
        compare(findChild(notice, "captureNoticeText").text, "Captura de tela salva em Imagens.")
        verify(findChild(win.contentItem, "brightnessVeil").visible)
        Brightness.set(100)
    }

    // Segurar a captura sem gravação rodando (nada aberto): tira foto.
    function test_heldCaptureWithoutRecording() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        verify(!Recording.recording)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "saved" }', win.contentItem)
        spy.target = Captures
        Input.trigger(Input.CaptureHeld)
        spy.wait(3000)
        verify(spy.signalArguments[0][0].endsWith(".png"))
    }

    // Galeria: a captura nova aparece; A abre o visualizador; X marca e apaga.
    function test_userPage() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        const home = findChild(win.contentItem, "homeScreen")
        home.openUser()
        tryCompare(win, "view", "user")
        const page = findChild(win.contentItem, "userScreen")
        verify(page)
        compare(findChild(page, "screenTitle").text, "Página de " + User.nickname)
        verify(/^LB-\d{4}-\d{4}-\d{4}$/.test(User.userId))
        tryVerify(() => findChild(page, "userId") !== null)
        verify(findChild(page, "userId").text.indexOf(User.userId) >= 0)
        // Configurações de amigos > Emitir novo ID do usuário.
        const old = User.userId
        FocusEngine.select(findChild(page, "section_settings"))
        compare(page.sectionId, "settings")
        tryVerify(() => findChild(page, "row_friends") !== null)
        findChild(page, "row_friends").confirmed()
        tryVerify(() => findChild(page, "row_newId") !== null)
        findChild(page, "row_newId").confirmed()
        verify(page.dialog !== null)
        findChild(page, "confirmationDialog").ok()
        verify(User.userId !== old)
        verify(/^LB-\d{4}-\d{4}-\d{4}$/.test(User.userId))
        page.closeSubscreen()
        // Apelido pela subtela.
        const nickname = User.nickname
        findChild(page, "row_nickname").confirmed()
        tryVerify(() => findChild(page, "nicknameField") !== null)
        findChild(page, "nicknameField").caption = "Teste"
        findChild(page, "saveNickname").confirmed()
        compare(User.nickname, "Teste")
        compare(page.subscreenCount, 0)
        compare(findChild(page, "screenTitle").text, "Página de Teste")
        User.nickname = nickname
        // B no menu volta para a Home, no ícone do usuário.
        page.goToMenu()
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
    }

    function test_controllers() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        findChild(win.contentItem, "homeScreen").openShortcut("controllers", "Controles")
        tryCompare(win, "view", "controllers")
        const view = findChild(win.contentItem, "controllersScreen")
        verify(findChild(view, "noControllers").visible)
        Input.connectController(901, Input.Xbox, "Controle A")
        Input.connectController(902, Input.PlayStation, "Controle B")
        compare(Input.controllers.length, 2)
        compare(Input.controllers[0].player, 1)
        compare(Input.controllers[1].family, "playstation")
        // Mudar ordem: o segundo aperta L + R primeiro e vira o jogador 1.
        findChild(view, "orderButton").confirmed()
        verify(Input.settingOrder)
        compare(Input.controllers[0].player, 0)
        Input.controllerButton(902, Input.LButton, true)
        Input.controllerButton(902, Input.RButton, true)
        Input.controllerButton(902, Input.LButton, false)
        Input.controllerButton(902, Input.RButton, false)
        compare(Input.controllers[0].id, 902)
        compare(Input.controllers[0].player, 1)
        Input.trigger(Input.Confirm)
        verify(!Input.settingOrder)
        compare(Input.controllers[0].id, 902)
        compare(Input.controllers[1].player, 2)
        compare(win.view, "controllers")
        Input.disconnectController(901)
        Input.disconnectController(902)
        compare(Input.controllers.length, 0)
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
    }

    function test_news() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        findChild(win.contentItem, "homeScreen").openShortcut("news", "Novidades")
        tryCompare(win, "view", "news")
        const view = findChild(win.contentItem, "newsScreen")
        verify(view.items.length >= 4)   // o canal do Lobby vem junto
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "article0")
        Input.trigger(Input.Confirm)
        compare(view.mode, "article")
        compare(findChild(view, "articleTitle").text, view.items[0].title)
        Input.trigger(Input.Back)
        compare(view.mode, "list")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "article0")
        // Lista de canais: A deixa de seguir o canal do Lobby.
        Input.trigger(Input.ActionY)
        compare(view.mode, "channels")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "channel_lblaunch")
        const before = view.items.length
        Input.trigger(Input.Confirm)
        verify(view.items.length < before)
        // A lista se refaz; a seleção volta para o mesmo canal.
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "channel_lblaunch" && FocusEngine.current.modelData.following === false)
        Input.trigger(Input.Confirm)
        compare(view.items.length, before)
        Input.trigger(Input.Back)
        compare(view.mode, "list")
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
    }

    function test_cartridges() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        findChild(win.contentItem, "homeScreen").openShortcut("cartridges", "Cartuchos digitais")
        tryCompare(win, "view", "cartridges")
        const view = findChild(win.contentItem, "cartridgesScreen")
        compare(view.cartridges.length, Library.games.length)
        verify(view.cartridges.length > 0)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "cartridge0")
        compare(findChild(view, "cartridgeName").text, Library.games[0].name)
        Input.trigger(Input.ActionY)
        verify(view.byName)
        verify(findChild(view, "summary").text.startsWith("Nome"))
        // + abre as Opções do software; B fecha e volta ao cartucho.
        Input.trigger(Input.Plus)
        verify(win.gameOptions !== null)
        compare(win.gameOptions.id, view.current.id)
        win.gameOptions = null
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName.startsWith("cartridge"))
        // A pergunta quem vai usar.
        Input.trigger(Input.Confirm)
        compare(Library.games[win.gameChoice].id, view.current.id)
        win.gameChoice = -1
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
    }

    function test_gallery() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "saved" }', win.contentItem)
        spy.target = Captures
        Input.trigger(Input.Capture)
        spy.wait(3000)
        const file = spy.signalArguments[0][0]
        findChild(win.contentItem, "homeScreen").openShortcut("gallery", "Galeria")
        tryCompare(win, "view", "gallery")
        const gallery = findChild(win.contentItem, "galleryScreen")
        tryVerify(() => gallery.items.some(i => i.path === file))
        compare(gallery.items[0].path, file)   // a mais nova primeiro
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "photo0")
        Input.trigger(Input.Confirm)
        compare(gallery.viewing, 0)
        verify(findChild(gallery, "viewer").visible)
        compare(findChild(gallery, "viewerPosition").text, "1 / " + gallery.items.length)
        // Captura nova com o visualizador aberto: continua na mesma foto.
        spy.clear()
        Input.trigger(Input.Capture)
        spy.wait(3000)
        const newOne = spy.signalArguments[0][0]
        tryVerify(() => gallery.items.some(i => i.path === newOne))
        compare(gallery.items[gallery.viewing].path, file)
        compare(gallery.viewing, 1)
        verify(gallery.viewing >= 0)
        Input.trigger(Input.Back)
        compare(gallery.viewing, -1)
        verify(Gallery.deleteItem([newOne]))
        tryVerify(() => !gallery.items.some(i => i.path === newOne))
        compare(win.view, "gallery")
        // Seleção múltipla: X entra, A marca, X pede para apagar.
        const total = gallery.items.length
        Input.trigger(Input.ActionX)
        verify(gallery.selecting)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "photo0")
        Input.trigger(Input.Confirm)
        compare(gallery.markedItems, [file])
        Input.trigger(Input.ActionX)
        verify(gallery.dialog !== null)
        findChild(gallery, "confirmationDialog").ok()
        tryCompare(gallery.items, "length", total - 1)
        verify(!gallery.selecting)
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
    }

    function test_theme() {
        compare(Theme.background, Qt.color("#2B2B2F"))
        compare(Theme.accent, Qt.color("#58D8A4"))
    }
}
