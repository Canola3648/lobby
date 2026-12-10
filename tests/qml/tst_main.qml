// Phase 0: the main window opens at 1280×720 with the theme background.
import QtQuick
import QtTest
import Lobby.Shell

TestCase {
    name: "MainWindow"

    function initTestCase() { User.firstBootDone = true; Settings.restoreDefaults() }

    Component {
        id: mainComponent
        Main {}
    }

    function test_sizeAndBackground() {
        const win = createTemporaryObject(mainComponent, null)
        verify(win, "the main window must be created")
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
        // Power > Sleep mode goes back to the lock.
        const home = findChild(win.contentItem, "homeScreen")
        verify(home)
        home.openShortcut("power", "Power")
        verify(win.openPower)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "sleep")
        verify(!win.openPower)
        // Only the Home button wakes it; no other button or the mouse.
        Input.trigger(Input.Confirm)
        Input.trigger(Input.Back)
        mouseMove(win.contentItem, 100, 100)
        mouseMove(win.contentItem, 300, 200)
        wait(50)
        compare(win.view, "sleep")
        Input.trigger(Input.Home)
        tryCompare(win, "view", "lock")
    }

    // Power > Turn off and Restart ask logind (in the tests they are only
    // recorded).
    function test_powerOffAndRestart() {
        const win = createTemporaryObject(mainComponent, null)
        tryCompare(win, "view", "lock")
        for (let i = 0; i < 4; ++i) Input.trigger(Input.Confirm)
        tryCompare(win, "view", "home")
        const home = findChild(win.contentItem, "homeScreen")
        home.openShortcut("power", "Power")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Down)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName.startsWith("option_") && FocusEngine.current.objectName !== "option_sleep")
        // Turn off is below Sleep mode (right); Restart on the left.
        if (FocusEngine.current.objectName !== "option_powerOff") Input.trigger(Input.Right)
        compare(FocusEngine.current.objectName, "option_powerOff")
        Input.trigger(Input.Confirm)
        compare(SystemState.lastPower(), "PowerOff")
        tryVerify(() => !win.openPower)
        home.openShortcut("power", "Power")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_sleep")
        Input.trigger(Input.Down)
        Input.trigger(Input.Left)
        compare(FocusEngine.current.objectName, "option_restart")
        Input.trigger(Input.Confirm)
        compare(SystemState.lastPower(), "Reboot")
    }

    // "Start" at the end of the first boot goes straight to Home, not to the lock.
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
        findChild(win.contentItem, "homeScreen").openShortcut("shop", "Shop")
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
        for (let i = 0; i < 2; ++i) Input.trigger(Input.Right) // Game 3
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
        // Moving up still lands on the game it came down from.
        Input.trigger(Input.Up)
        compare(FocusEngine.current.objectName, "tile2")
        // Profile: comes back selected on the user icon.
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

    // A on the tile of a closed game asks who will use it; A on the card opens
    // it.
    function openByTile(win) {
        Input.trigger(Input.Confirm)
        verify(win.gameChoice >= 0)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "userCard")
        Input.trigger(Input.Confirm)
    }

    // Holding Home opens the quick menu; Home or B close it.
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

    // Phase 5 criterion: open from Home, go back with Home and resume.
    function test_gameByHome() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => Library.games.length > 0)
        compare(Library.games[0].name, "Test game")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        compare(findChild(win.contentItem, "gameName").text, "Test game")
        openByTile(win)
        verify(Execution.isRunning)
        tryCompare(win, "view", "game")
        verify(Input.gameMode)
        verify(findChild(win.contentItem, "gameLayer").visible)
        verify(!findChild(win.contentItem, "stage").visible)
        // Home: goes back to Home with the open game on the first tile.
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        verify(!Input.gameMode)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        verify(FocusEngine.current.isRunning)
        // Home again (or A on the tile) resumes.
        Input.trigger(Input.Home)
        tryCompare(win, "view", "game")
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.Confirm)
        tryCompare(win, "view", "game")
        // Quick menu on top of the game: the shell listens to the buttons
        // again.
        Input.trigger(Input.HomeHeld)
        verify(win.quickMenuOpen)
        verify(!Input.gameMode)
        verify(findChild(win.contentItem, "stage").visible)
        Input.trigger(Input.Back)
        verify(Input.gameMode)
        // X closes, with confirmation.
        Input.trigger(Input.Home)
        tryCompare(win, "view", "home")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        verify(findChild(win.contentItem, "markRunning").visible)
        Input.trigger(Input.ActionX)
        verify(win.dialog !== null)
        const dialog = findChild(win.contentItem, "confirmationDialog")
        verify(dialog)
        compare(findChild(dialog, "subtitle").text, "Unsaved data will be lost.")
        dialog.ok()
        tryVerify(() => !Execution.isRunning, 3000)
        compare(win.view, "home")
    }

    // Closing from Home using only the controller: X, go to "Close" and A.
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
        // Focus starts on "Cancel" (user request): goes to "Close" and confirms.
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

    // The game exited on its own: goes back to Home.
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

    // B on "Who will use" goes back to Home without opening anything; "+" leads
    // to Users.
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

    // + on a game opens the Software options; B closes and goes back to the
    // tile.
    function test_gameOptions() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        Input.trigger(Input.Plus)
        verify(win.gameOptions !== null)
        const options = findChild(win.contentItem, "gameOptions")
        verify(options)
        compare(findChild(options, "optionsName").text, "Test game")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "category_info")
        tryVerify(() => !options.loading, 5000)
        compare(options.details.command, "sleep 60")
        Input.trigger(Input.Down)
        Input.trigger(Input.Down)
        compare(options.category, "manage")
        Input.trigger(Input.Right)
        // Without gamescope installed its row is disabled and skipped.
        compare(FocusEngine.current.objectName, Library.gamescopeInstalled() ? "option_gamescope" : "option_delete")
        Input.trigger(Input.Back)  // goes back to the category
        compare(FocusEngine.current.objectName, "category_manage")
        Input.trigger(Input.Back)  // closes
        verify(win.gameOptions === null)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "tile0")
        // On an empty slot, + opens nothing.
        Input.trigger(Input.Right)
        Input.trigger(Input.Plus)
        verify(win.gameOptions === null)
    }

    // No backlight (tests, monitor): software brightness with a veil.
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
        compare(Brightness.value, 20)   // never turns off completely
        Brightness.set(100)
        verify(!veil.visible)
    }

    // Screenshot: saves the PNG and shows the notice in the corner.
    function test_capture() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "saved" }', win.contentItem)
        spy.target = Captures
        Brightness.set(50)   // the brightness veil does not go into the picture
        Input.trigger(Input.Capture)
        spy.wait(3000)
        const file = spy.signalArguments[0][0]
        verify(file.endsWith(".png"))
        verify(file.indexOf("/screenshots/Lobby_") >= 0)
        const notice = findChild(win.contentItem, "captureToast")
        verify(notice.visible)
        compare(findChild(notice, "captureNoticeText").text, "Screenshot saved to Pictures.")
        verify(findChild(win.contentItem, "brightnessVeil").visible)
        Brightness.set(100)
    }

    // Holding capture without recording running (nothing open): takes a
    // picture.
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

    // Gallery: the new screenshot shows up; A opens the viewer; X marks and
    // deletes.
    function test_userPage() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        const home = findChild(win.contentItem, "homeScreen")
        home.openUser()
        tryCompare(win, "view", "user")
        const page = findChild(win.contentItem, "userScreen")
        verify(page)
        compare(findChild(page, "screenTitle").text, "Page of " + User.nickname)
        verify(/^LB-\d{4}-\d{4}-\d{4}$/.test(User.userId))
        tryVerify(() => findChild(page, "userId") !== null)
        verify(findChild(page, "userId").text.indexOf(User.userId) >= 0)
        // Friend settings > Issue new user ID.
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
        // Nickname through the subscreen.
        const nickname = User.nickname
        findChild(page, "row_nickname").confirmed()
        tryVerify(() => findChild(page, "nicknameField") !== null)
        findChild(page, "nicknameField").caption = "Test"
        findChild(page, "saveNickname").confirmed()
        compare(User.nickname, "Test")
        compare(page.subscreenCount, 0)
        compare(findChild(page, "screenTitle").text, "Page of Test")
        User.nickname = nickname
        // B on the menu goes back to Home, on the user icon.
        page.goToMenu()
        Input.trigger(Input.Back)
        tryCompare(win, "view", "home")
    }

    function test_controllers() {
        const win = createTemporaryObject(mainComponent, null)
        win.view = "home"
        waitForRendering(win.contentItem)
        findChild(win.contentItem, "homeScreen").openShortcut("controllers", "Controllers")
        tryCompare(win, "view", "controllers")
        const view = findChild(win.contentItem, "controllersScreen")
        verify(findChild(view, "noControllers").visible)
        Input.connectController(901, Input.Xbox, "Controller A")
        Input.connectController(902, Input.PlayStation, "Controller B")
        compare(Input.controllers.length, 2)
        compare(Input.controllers[0].player, 1)
        compare(Input.controllers[1].family, "playstation")
        // Change order: the second one presses L + R first and becomes player
        // 1.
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
        findChild(win.contentItem, "homeScreen").openShortcut("news", "News")
        tryCompare(win, "view", "news")
        const view = findChild(win.contentItem, "newsScreen")
        verify(view.items.length >= 4)   // the Lobby channel ships with it
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "article0")
        Input.trigger(Input.Confirm)
        compare(view.mode, "article")
        compare(findChild(view, "articleTitle").text, view.items[0].title)
        Input.trigger(Input.Back)
        compare(view.mode, "list")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "article0")
        // Channel list: A unfollows the Lobby channel.
        Input.trigger(Input.ActionY)
        compare(view.mode, "channels")
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "channel_lblaunch")
        const before = view.items.length
        Input.trigger(Input.Confirm)
        verify(view.items.length < before)
        // The list is rebuilt; the selection goes back to the same channel.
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
        findChild(win.contentItem, "homeScreen").openShortcut("cartridges", "Digital cartridges")
        tryCompare(win, "view", "cartridges")
        const view = findChild(win.contentItem, "cartridgesScreen")
        compare(view.cartridges.length, Library.games.length)
        verify(view.cartridges.length > 0)
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "cartridge0")
        compare(findChild(view, "cartridgeName").text, Library.games[0].name)
        Input.trigger(Input.ActionY)
        verify(view.byName)
        verify(findChild(view, "summary").text.startsWith("Name"))
        // + opens the Software options; B closes and goes back to the
        // cartridge.
        Input.trigger(Input.Plus)
        verify(win.gameOptions !== null)
        compare(win.gameOptions.id, view.current.id)
        win.gameOptions = null
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName.startsWith("cartridge"))
        // A asks who will use it.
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
        findChild(win.contentItem, "homeScreen").openShortcut("gallery", "Gallery")
        tryCompare(win, "view", "gallery")
        const gallery = findChild(win.contentItem, "galleryScreen")
        tryVerify(() => gallery.items.some(i => i.path === file))
        compare(gallery.items[0].path, file)   // the newest first
        tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "photo0")
        Input.trigger(Input.Confirm)
        compare(gallery.viewing, 0)
        verify(findChild(gallery, "viewer").visible)
        compare(findChild(gallery, "viewerPosition").text, "1 / " + gallery.items.length)
        // New screenshot with the viewer open: stays on the same picture.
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
        // Multiple selection: X enters, A marks, X asks to delete.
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
