import QtQuick
import Lobby.Shell

Column {
    property var view
    readonly property bool hasReader: Settings.exists("/sys/class/nfc")
    Message {
        objectName: "nfcMessage"
        caption: parent.hasReader ? qsTr("NFC reader found. Figure registration arrives with compatible games.")
                                : qsTr("No NFC reader was found on this device.")
    }
}
