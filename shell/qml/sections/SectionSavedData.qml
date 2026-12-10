import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    Component.onCompleted: Storage.refresh()

    // Barras de espaço dos discos (mockup: duas barras lado a lado).
    Item {
        width: parent.width; height: 96
        Row {
            x: 16; y: 4; width: parent.width - 32
            spacing: 40
            Repeater {
                model: Storage.disks
                Column {
                    id: disk
                    required property var modelData
                    objectName: "disk"
                    width: (parent.width - 40) / 2
                    spacing: 8
                    Text { text: disk.modelData.name; color: Theme.text; font.pixelSize: 15 }
                    Rectangle {
                        width: parent.width; height: 8
                        color: "transparent"
                        border { color: Theme.softText; width: 1 }
                        Rectangle { width: parent.width * disk.modelData.busy; height: parent.height; color: Theme.softText }
                    }
                    Item {
                        width: parent.width; height: 24
                        Text { anchors.bottom: parent.bottom; text: "Espaço disponível"; color: Theme.softText; font.pixelSize: 12 }
                        Text { anchors { right: parent.right; bottom: parent.bottom } text: disk.modelData.free; color: Theme.text; font.pixelSize: 19 }
                    }
                }
            }
        }
    }
    GroupTitle { caption: "Capturas, vídeos e downloads" }
    YesNoRow {
        objectName: "row_recordVideo"
        visible: Recording.isAvailable
        label: "Gravar os últimos 30 segundos"
        key: "capture/recordVideo"
        note: "Com um software aberto, segure o botão de captura para salvar em Vídeos os últimos 30 segundos. Usa um pouco da GPU (ou do processador) enquanto o software está aberto."
    }
    Repeater {
        model: Storage.folders
        SettingRow {
            required property var modelData
            label: modelData.name
            value: modelData.size
            note: modelData.path
            onConfirmed: Storage.refresh()
        }
    }
}
