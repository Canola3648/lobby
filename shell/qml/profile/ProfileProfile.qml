// Perfil: ícone (com lápis), apelido, estado, ID do usuário e histórico de jogo.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view

    function totalDuration(s) {
        if (s < 60) return qsTr("Played for less than 1 minute.")
        if (s < 3600) { const m = Math.floor(s / 60); return qsTr("Played for ") + m + (m === 1 ? qsTr(" minute.") : qsTr(" minutes.")) }
        const h = Math.floor(s / 3600)
        return qsTr("Played for at least ") + h + (h === 1 ? qsTr(" hour.") : qsTr(" hours."))
    }

    Item {
        width: parent.width; height: 170 + 28
        FocusableArea {
            id: icon
            objectName: "editIcon"
            width: 170; height: 170
            onConfirmed: sectionItem.view.openSubscreen(qsTr("Edit icon"), editIcon)
            Avatar { size: 170; round: false }
            Rectangle {
                anchors.fill: parent
                color: "transparent"
                border { color: icon.selected ? Theme.accent : "transparent"; width: 3 }
            }
            Rectangle {
                anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
                width: 36; height: 36; radius: 18
                color: Theme.panel
                border { color: Theme.text; width: 2 }
                Text { anchors.centerIn: parent; text: "✎"; color: Theme.text; font.pixelSize: 18 }
            }
        }
        Column {
            x: 170 + 28; width: parent.width - x
            FocusableArea {
                id: nickname
                objectName: "editNickname"
                width: parent.width; height: 64
                onConfirmed: sectionItem.view.openSubscreen(qsTr("Nickname"), editNickname)
                Rectangle {
                    anchors.fill: parent
                    color: Theme.selected
                    border { color: nickname.selected ? Theme.accent : Theme.line; width: nickname.selected ? 3 : 1 }
                }
                Text {
                    objectName: "nickname"
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 60
                    text: User.nickname
                    color: Theme.text
                    font { pixelSize: 28; weight: Font.Medium }
                    elide: Text.ElideRight
                }
                Text { anchors { right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter } text: "✎"; color: Theme.text; font.pixelSize: 20 }
            }
            FocusableArea {
                id: onlineRow
                objectName: "onlineRow"
                width: parent.width; height: 56
                // Desconectado: A conecta de novo.
                onConfirmed: if (Social.currentState === "locked") Social.requestInput()
                Rectangle {
                    anchors.fill: parent
                    visible: onlineRow.selected
                    color: Theme.selected
                    border { color: Theme.accent; width: 3 }
                }
                // Estado no Serviço online (TermChat): ponto verde quando online.
                Rectangle {
                    id: onlineDot
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    width: 12; height: 12; radius: 6
                    color: Social.currentState === "online" ? Theme.accent : "transparent"
                    border { color: Social.currentState === "online" ? Theme.accent : Theme.softText; width: 2 }
                }
                Text {
                    objectName: "onlineState"
                    anchors { left: onlineDot.right; leftMargin: 10; verticalCenter: parent.verticalCenter }
                    text: Social.stateText
                    color: Social.currentState === "online" ? Theme.text : Theme.softText
                    font.pixelSize: 18
                }
                Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
            }
            Text {
                objectName: "userId"
                x: 18; topPadding: 14
                textFormat: Text.StyledText
                text: qsTr("User ID: <font size=\"4\" color=\"") + Theme.text + "\">" + User.userId + "</font>"
                color: Theme.softText
                font.pixelSize: 15
            }
        }
    }
    GroupTitle { caption: qsTr("Play history") }
    Repeater {
        id: history
        model: Library.history(Library.historyRevision)
        Item {
            required property var modelData
            width: sectionItem.width; height: 74
            Rectangle {
                id: thumbnail
                y: 11; width: 52; height: 52
                color: modelData.colorValue
                Image {
                    anchors.fill: parent; anchors.margins: 6
                    visible: modelData.icon !== ""
                    source: modelData.icon
                    sourceSize: Qt.size(104, 104)
                    fillMode: Image.PreserveAspectFit
                }
            }
            Column {
                anchors { left: thumbnail.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                Text { text: modelData.name; color: Theme.text; font.pixelSize: 17 }
                Text { objectName: "playTime"; text: sectionItem.totalDuration(modelData.seconds); color: Theme.secondaryText; font.pixelSize: 13 }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.weakLine }
        }
    }
    Text {
        objectName: "noHistory"
        visible: history.count === 0
        topPadding: 16
        text: qsTr("No play history.")
        color: Theme.secondaryText
        font.pixelSize: 15
    }

    Component { id: editNickname; EditNickname { view: sectionItem.view } }
    Component { id: editIcon; SectionAvatar { view: sectionItem.view } }
}
