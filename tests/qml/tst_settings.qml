// Settings: section menu, entering and leaving the rows, yes/no, choice panel,
// dialog, subscreen, theme and going back to Home.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 1280; height: 720
    Rectangle { anchors.fill: parent; color: Theme.background }

    Component {
        id: screenComponent
        SettingsScreen {}
    }

    TestCase {
        name: "Settings"
        when: windowShown

        function init() { Settings.restoreDefaults() }

        function create() {
            const t = createTemporaryObject(screenComponent, root)
            verify(t)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "section_support")
            return t
        }
        function goToSection(t, id) {
            for (let i = 0; i < 20 && FocusEngine.current.objectName !== "section_" + id; ++i)
                Input.trigger(Input.Down)
            compare(FocusEngine.current.objectName, "section_" + id)
            tryVerify(() => t.sectionId === id)
        }
        function capture(t, name) {
            if (capturesFolder) grabImage(root).save(capturesFolder + "/" + name + ".png")
        }

        function test_menuShowsSectionAndBack() {
            const t = create()
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "back" }', root)
            spy.target = t
            Input.trigger(Input.Down)
            compare(t.sectionId, "airplane")
            Input.trigger(Input.Up)
            compare(t.sectionId, "support")
            // Right enters the rows; Left goes back to the menu.
            Input.trigger(Input.Right)
            verify(t.inList)
            compare(FocusEngine.current.objectName, "row_health")
            Input.trigger(Input.Down)
            compare(FocusEngine.current.objectName, "row_errors")
            Input.trigger(Input.Down) // last row: does not leave the list
            compare(FocusEngine.current.objectName, "row_errors")
            Input.trigger(Input.Left)
            verify(!t.inList)
            compare(FocusEngine.current.objectName, "section_support")
            // B on the rows goes back to the menu; B on the menu leaves.
            Input.trigger(Input.Confirm)
            verify(t.inList)
            Input.trigger(Input.Back)
            verify(!t.inList)
            compare(spy.count, 0)
            Input.trigger(Input.Back)
            compare(spy.count, 1)
        }

        function test_yesNo() {
            const t = create()
            goToSection(t, "lock")
            Input.trigger(Input.Right)
            const row = FocusEngine.current
            compare(row.objectName, "row_sleepLock")
            compare(row.value, "Yes")
            Input.trigger(Input.Confirm)
            compare(row.value, "No")
            verify(!Settings.blockInSleep)
            Input.trigger(Input.Confirm)
            verify(Settings.blockInSleep)
        }

        function test_choicePanel() {
            const t = create()
            goToSection(t, "sleep")
            Input.trigger(Input.Right)
            const row = FocusEngine.current
            compare(row.objectName, "row_automaticSleep")
            compare(row.value, "10 minutes")
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "choicePanel") !== null)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_3")
            capture(t, "panel")
            // B closes without changing and gives the selection back.
            Input.trigger(Input.Back)
            tryVerify(() => findChild(t, "choicePanel") === null)
            compare(FocusEngine.current, row)
            verify(t.inList)
            // Escolher "30 minutos".
            Input.trigger(Input.Confirm)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_3")
            Input.trigger(Input.Down)
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "choicePanel") === null)
            compare(Settings.automaticSleep, 30)
            compare(row.value, "30 minutes")
            compare(FocusEngine.current, row)
        }

        function test_restoreDialog() {
            Settings.set("theme", "light")
            const t = create()
            goToSection(t, "system")
            capture(t, "system")
            Input.trigger(Input.Right)
            while (FocusEngine.current.objectName !== "row_restore") Input.trigger(Input.Down)
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "confirmationDialog") !== null)
            // Starts on Cancel.
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "cancelButton")
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "confirmationDialog") === null)
            verify(Settings.lightTheme)
            Input.trigger(Input.Confirm)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "cancelButton")
            Input.trigger(Input.Right)
            compare(FocusEngine.current.objectName, "okButton")
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "confirmationDialog") === null)
            verify(!Settings.lightTheme)
            compare(FocusEngine.current.objectName, "row_restore")
        }

        function test_lightTheme() {
            const t = create()
            goToSection(t, "themes")
            Input.trigger(Input.Right)
            compare(FocusEngine.current.objectName, "theme_light")
            Input.trigger(Input.Confirm)
            verify(Theme.isLight)
            compare(FocusEngine.current.value, "Active")
            capture(t, "tema-claro")
            Input.trigger(Input.Down)
            Input.trigger(Input.Confirm)
            verify(!Theme.isLight)
        }

        function test_subscreenBackToRow() {
            const t = create()
            goToSection(t, "controllers")
            Input.trigger(Input.Right)
            while (FocusEngine.current.objectName !== "row_advanced") Input.trigger(Input.Down)
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "subscreen") !== null)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "row_layout")
            compare(FocusEngine.current.value, "Automatic")
            // Choose "Right button" inside the subscreen.
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "choicePanel") !== null)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "option_0")
            Input.trigger(Input.Down)
            Input.trigger(Input.Down)
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "choicePanel") === null)
            compare(Settings.value("controllers/layout"), 2)
            // B on the panel does not close the subscreen; the next B does.
            compare(FocusEngine.current.objectName, "row_layout")
            capture(t, "subscreen")
            Input.trigger(Input.Back)
            tryVerify(() => findChild(t, "subscreen") === null)
            compare(FocusEngine.current.objectName, "row_advanced")
            verify(t.inList)
        }

        function test_manageData() {
            const t = create()
            goToSection(t, "savedData")
            tryVerify(() => Storage.disks.length >= 1)
            compare(Storage.disks[0].name, "System disk")
            verify(Storage.disks[0].free.endsWith("B"))
            compare(Storage.folders.length, 3)
            tryVerify(() => Storage.folders[0].size !== "…", 5000)
            capture(t, "savedData")
        }

        function test_internet() {
            const t = create()
            goToSection(t, "internet")
            const info = findChild(t, "info_connection")
            verify(info)
            verify(["Wired connection", "Wi-Fi connection", "Not connected"].indexOf(info.value) >= 0)
            capture(t, "internet")
            // Test connection (fake values, no network): indicator, then the full table.
            Input.trigger(Input.Right)
            Input.trigger(Input.Down)
            compare(FocusEngine.current.objectName, "row_test")
            Input.trigger(Input.Confirm)
            tryCompare(t, "subscreenCount", 1)
            verify(ConnectionTest.isRunning)
            const currentState = findChild(t, "testState")
            compare(currentState.text, "Testing the connection...\nPlease wait.")
            tryVerify(() => ConnectionTest.done, 3000)
            compare(currentState.text, "The connection test is complete.")
            compare(findChild(t, "test_3").value, "Normal")
            compare(findChild(t, "test_4").value, "20.5 Mbps")
            capture(t, "internet-teste")
            Input.trigger(Input.Back)
            tryCompare(t, "subscreenCount", 0)
            // Internet settings: the cable row is always there.
            Input.trigger(Input.Up)
            Input.trigger(Input.Confirm)
            tryCompare(t, "subscreenCount", 1)
            verify(findChild(t, "network_cable"))
            capture(t, "internet-redes")
        }

        function test_avatar() {
            const colorBefore = String(User.iconColor)
            const t = create()
            goToSection(t, "avatar")
            Input.trigger(Input.Right)
            compare(FocusEngine.current.objectName, "row_iconColor")
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "choicePanel") !== null)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName.startsWith("option_"))
            const before = parseInt(FocusEngine.current.objectName.slice(7))
            Input.trigger(before === 0 ? Input.Down : Input.Up)
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "choicePanel") === null)
            verify(!Qt.colorEqual(User.iconColor, colorBefore))
            User.iconColor = colorBefore
        }

        function test_manualDateAndTime() {
            const t = create()
            goToSection(t, "system")
            Input.trigger(Input.Right)
            while (FocusEngine.current.objectName !== "row_dateTime") Input.trigger(Input.Down)
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "subscreen") !== null)
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "row_automaticTime")
            capture(t, "data-hora")
            Input.trigger(Input.Back)
            tryVerify(() => findChild(t, "subscreen") === null)
            compare(FocusEngine.current.objectName, "row_dateTime")
        }

        function test_newUserValidates() {
            const t = create()
            goToSection(t, "users")
            Input.trigger(Input.Right)
            while (FocusEngine.current.objectName !== "row_addUser") Input.trigger(Input.Down)
            if (!Users.isAvailable) return
            Input.trigger(Input.Confirm)
            tryVerify(() => findChild(t, "subscreen") !== null)
            capture(t, "novo-usuario")
            Input.trigger(Input.Back)
            tryVerify(() => findChild(t, "subscreen") === null)
        }

        function test_sliderRow() {
            const t = createTemporaryQmlObject('import QtQuick; import Lobby.Shell; Column { width: 600; SliderRow { property int last: -1; value: 50; onChange: (v) => { last = v; value = v } } }', root)
            const l = t.children[0]
            FocusEngine.scope = t
            FocusEngine.select(l)
            Input.trigger(Input.Right)
            compare(l.value, 55)
            Input.trigger(Input.Left)
            Input.trigger(Input.Left)
            compare(l.value, 45)
            compare(FocusEngine.current, l) // did not leave the row
        }
    }
}
