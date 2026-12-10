import QtQuick
import Lobby.Shell

Column {
    property var view
    YesNoRow { label: "Notificações de downloads concluídos"; key: "notifications/downloads" }
    YesNoRow { label: "Notificações de amigos"; key: "notifications/friends" }
    YesNoRow { label: "Notificações do Serviço online"; key: "notifications/online" }
    YesNoRow { objectName: "row_notificationSound"; label: "Som das notificações"; key: "notifications/sound" }
}
