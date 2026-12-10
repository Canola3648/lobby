import QtQuick
import Lobby.Shell

Column {
    property var view
    readonly property bool hasReader: Settings.exists("/sys/class/nfc")
    Message {
        objectName: "nfcMessage"
        caption: parent.hasReader ? "Leitor NFC encontrado. O registro de figuras chega com os jogos compatíveis."
                                : "Nenhum leitor NFC foi encontrado neste aparelho."
    }
}
