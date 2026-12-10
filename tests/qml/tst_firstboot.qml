// First boot: steps, profile validation and completion.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: root
    width: 1280; height: 720

    Component { id: comp; FirstBootScreen {} }

    TestCase {
        name: "FirstBoot"
        when: windowShown

        function create(needsAdmin) {
            User.firstBootDone = false
            const t = createTemporaryObject(comp, root)
            if (needsAdmin) t.adminStart = false
            else t.adminStart = true
            return t
        }

        function test_noAdminStep() {
            const t = create(false)
            compare(t.current, "welcome")
            Input.trigger(Input.Confirm)
            compare(t.current, "profile")
            Input.trigger(Input.Back)
            compare(t.current, "welcome")
            Input.trigger(Input.Confirm)
            // Chooses the 3rd color and saves with +.
            tryVerify(() => FocusEngine.current !== null)
            FocusEngine.select(findChild(t, "color2"))
            Input.trigger(Input.Confirm)
            compare(t.colorValue, 2)
            Input.trigger(Input.Plus)
            compare(t.current, "ready")
            compare(String(User.iconColor), "#7a44c9")
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "done" }', root)
            spy.target = t
            tryVerify(() => FocusEngine.current && FocusEngine.current.objectName === "startButton")
            Input.trigger(Input.Confirm)
            compare(spy.count, 1)
            verify(User.firstBootDone)
        }

        function test_profileValidation() {
            const t = create(false)
            Input.trigger(Input.Confirm)
            t.nickname = "  "
            Input.trigger(Input.Plus)
            compare(t.current, "profile")
            compare(t.profileError, "Type a nickname.")
            t.nickname = "Maou"
            t.changePassword = true
            findChild(t, "newPassword").caption = "abc"
            Input.trigger(Input.Plus)
            compare(t.profileError, "Type the current password.")
            findChild(t, "currentPassword").caption = "x"
            Input.trigger(Input.Plus)
            compare(t.profileError, "The new password must have at least 4 characters.")
            findChild(t, "newPassword").caption = "abcd"
            findChild(t, "passwordConfirm").caption = "abce"
            Input.trigger(Input.Plus)
            compare(t.profileError, "The new passwords do not match.")
        }

        function test_adminStepCanBeSkipped() {
            const t = create(true)
            Input.trigger(Input.Confirm)
            compare(t.current, "admin")
            // Without choosing, A does not move on (it only selects/edits the
            // field).
            Input.trigger(Input.Plus)
            compare(t.current, "admin")
            Input.trigger(Input.Confirm) // make administrator without a password: asks for the password
            FocusEngine.select(findChild(t, "makeAdminButton"))
            Input.trigger(Input.Confirm)
            compare(t.adminError, "Type the root password.")
            FocusEngine.select(findChild(t, "notNowButton"))
            Input.trigger(Input.Confirm)
            compare(t.adminState, "skipped")
            compare(t.current, "admin")
            tryVerify(() => FocusEngine.current === null)
            Input.trigger(Input.Confirm)
            compare(t.current, "profile")
        }
    }
}
