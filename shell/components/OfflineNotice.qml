// O que as seções de amigos mostram sem o Serviço online aberto: o motivo e,
// com o cofre trancado, uma linha para conectar.
import QtQuick
import Lobby.Shell

Column {
    width: parent ? parent.width : 600
    Message {
        caption: !Social.isAvailable
               ? "O Serviço online não está rodando neste aparelho. Ele precisa do termchatd (instalado junto com o Lobby)."
               : Social.currentState === "locked" ? "Você está desconectado do Serviço online." : "Conectando ao Serviço online..."
    }
    Item { width: 1; height: 24 }
    SettingRow {
        objectName: "goOnlineRow"
        visible: Social.currentState === "locked"
        label: "Conectar ao Serviço online"
        onConfirmed: Social.requestInput()
    }
}
