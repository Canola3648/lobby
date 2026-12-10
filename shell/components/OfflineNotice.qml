// O que as seções de amigos mostram sem o Serviço online aberto: o motivo e,
// com o cofre trancado, uma linha para conectar.
import QtQuick
import Lobby.Shell

Column {
    width: parent ? parent.width : 600
    Message {
        caption: !Social.isAvailable
               ? qsTr("The online service is not running on this device. It needs termchatd (installed with Lobby).")
               : Social.currentState === "locked" ? qsTr("You are disconnected from the online service.") : qsTr("Connecting to the online service...")
    }
    Item { width: 1; height: 24 }
    SettingRow {
        objectName: "goOnlineRow"
        visible: Social.currentState === "locked"
        label: qsTr("Connect to the online service")
        onConfirmed: Social.requestInput()
    }
}
