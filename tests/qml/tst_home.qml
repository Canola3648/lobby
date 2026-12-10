// Home: initial selection, Netflix-style scrolling, shortcuts and going back to
// the last game.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 1280; height: 720

    Component {
        id: homeComponent
        HomeScreen {}
    }

    function games(n) {
        const list = []
        for (let i = 0; i < n; ++i) list.push({ name: "Game " + (i + 1), colorValue: "#445566" })
        return list
    }

    TestCase {
        name: "Home"
        when: windowShown

        function create(n) {
            const home = createTemporaryObject(homeComponent, root, { games: root.games(n) })
            verify(home)
            return home
        }
        function child(home, name) { return findChild(home, name) }

        function test_start() {
            const home = create(3)
            compare(FocusEngine.current, child(home, "tile0"))
            compare(child(home, "gameName").text, "Game 1")
            compare(child(home, "shortcutName").text, "")
        }

        function test_emptiesAreSelectableToTheEnd() {
            const home = create(3)
            const row = child(home, "row")
            for (let i = 0; i < 3; ++i) Input.trigger(Input.Right)
            compare(FocusEngine.current, child(home, "tile3"))
            compare(child(home, "gameName").text, "") // an empty slot has no name
            for (let i = 0; i < 20; ++i) Input.trigger(Input.Right)
            compare(FocusEngine.current, child(home, "tile11"))
            tryCompare(row, "contentX", row.contentWidth - row.width)
            // Confirming on an empty slot starts nothing.
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "startGame" }', root)
            spy.target = home
            Input.trigger(Input.Confirm)
            compare(spy.count, 0)
        }

        // Touch: tapping the tile opens the game; dragging the row scrolls
        // without opening.
        function test_touchTapsAndDrags() {
            const home = create(14)
            const row = child(home, "row")
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "startGame" }', root)
            spy.target = home
            const tile1 = child(home, "tile1")
            const center = tile1.mapToItem(root, tile1.width / 2, tile1.height / 2)
            touchEvent(root).press(0, root, center.x, center.y).commit()
            touchEvent(root).release(0, root, center.x, center.y).commit()
            tryCompare(spy, "count", 1)
            compare(spy.signalArguments[0][0], 1)
            compare(FocusEngine.current, tile1)
            // Dragging to the left: the row moves and no game opens.
            const y = center.y
            let ev = touchEvent(root)
            ev.press(0, root, 900, y).commit()
            for (let x = 880; x >= 300; x -= 40) { wait(16); touchEvent(root).move(0, root, x, y).commit() }
            touchEvent(root).release(0, root, 300, y).commit()
            tryVerify(() => row.contentX > 200)
            compare(spy.count, 1)
            verify(!Input.showCursor)
        }

        function test_rowGrowsWithMoreThan12Games() {
            compare(create(0).totalTiles, 12)
            compare(create(12).totalTiles, 12)
            const home = create(14)
            compare(home.totalTiles, 14)
            for (let i = 0; i < 20; ++i) Input.trigger(Input.Right)
            compare(FocusEngine.current, child(home, "tile13"))
            compare(child(home, "gameName").text, "Game 14")
        }

        function test_netflixScroll() {
            const home = create(12)
            const row = child(home, "row")
            for (let i = 0; i < 3; ++i) Input.trigger(Input.Right)
            compare(row.contentX, 0) // 4 whole tiles visible: does not scroll yet
            Input.trigger(Input.Right) // 5º tile
            tryCompare(row, "contentX", 284)
            for (let i = 0; i < 10; ++i) Input.trigger(Input.Right)
            compare(FocusEngine.current, child(home, "tile11"))
            // Stops with a 60 px margin after the last tile.
            tryCompare(row, "contentX", row.contentWidth - row.width)
            const last = child(home, "tile11")
            compare(row.width - (last.x + last.width - row.contentX), 60)
            // Going back, scrolls the minimum for the tile to fit with the left
            // margin.
            for (let i = 0; i < 11; ++i) Input.trigger(Input.Left)
            tryCompare(row, "contentX", 0)
        }

        function test_shortcutsAndBack() {
            const home = create(12)
            Input.trigger(Input.Right)
            Input.trigger(Input.Right) // tile2
            Input.trigger(Input.Down)
            verify(FocusEngine.current.objectName.startsWith("shortcut_"))
            verify(child(home, "shortcutName").text.length > 0)
            compare(child(home, "gameName").text, "")
            Input.trigger(Input.Right)
            Input.trigger(Input.Right)
            // Moving up goes back to the last selected game.
            Input.trigger(Input.Up)
            compare(FocusEngine.current, child(home, "tile2"))
            // From the game to the user and back.
            Input.trigger(Input.Up)
            compare(FocusEngine.current, child(home, "user"))
            Input.trigger(Input.Down)
            compare(FocusEngine.current, child(home, "tile2"))
        }

        function test_firstShortcutDoesNotJumpUp() {
            const home = create(3)
            FocusEngine.select(child(home, "shortcut_browser"))
            Input.trigger(Input.Left)
            compare(FocusEngine.current, child(home, "shortcut_browser"))
        }

        function test_confirmShortcut() {
            const home = create(3)
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "openShortcut" }', root)
            spy.target = home
            FocusEngine.select(child(home, "shortcut_power"))
            Input.trigger(Input.Confirm)
            compare(spy.count, 1)
            compare(spy.signalArguments[0][0], "power")
        }

        function test_mouseScrollsWithWheel() {
            const home = create(12)
            const row = child(home, "row")
            mouseWheel(row, 300, 100, 0, -120)
            tryCompare(row, "contentX", 284)
            mouseWheel(row, 300, 100, 0, 120)
            tryCompare(row, "contentX", 0)
        }
    }
}
