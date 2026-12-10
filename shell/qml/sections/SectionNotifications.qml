import QtQuick
import Lobby.Shell

Column {
    property var view
    YesNoRow { label: qsTr("Finished download notifications"); key: "notifications/downloads" }
    YesNoRow { label: qsTr("Friend notifications"); key: "notifications/friends" }
    YesNoRow { label: qsTr("Online service notifications"); key: "notifications/online" }
    YesNoRow { objectName: "row_notificationSound"; label: qsTr("Notification sound"); key: "notifications/sound" }
}
