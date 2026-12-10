// Sleep mode: monitor off (DPMS) and a black screen. Only the Home button wakes
// it (on the keyboard, the Super key, which is its Home). On waking, goes to
// the lock screen.
import QtQuick
import Lobby.Shell

Rectangle {
    id: view
    objectName: "sleepScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight
    color: "black"

    signal wake()

    Component.onCompleted: FocusEngine.scope = view
    // Waits for the black frame to reach the screen (on the first frame Qt
    // still sets the monitor mode, which would turn it back on).
    Timer { interval: 400; running: true; onTriggered: DisplayPower.powerOff() }
    Component.onDestruction: DisplayPower.turnOn()

    Connections {
        target: Input
        function onActionFired(action) { if (action === Input.Home) view.wake() }
    }
}
