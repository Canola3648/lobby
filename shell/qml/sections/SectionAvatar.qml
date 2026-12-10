import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property var colors: ["#E0683A", "#2F5FD0", "#7A44C9", "#1C7F72", "#B83A3A", "#9A6A12", "#3E6B3A", "#8A3B5C"]
    readonly property var colorNames: [qsTr("Orange"), qsTr("Blue"), qsTr("Purple"), qsTr("Teal"), qsTr("Red"), qsTr("Mustard"), qsTr("Green"), qsTr("Wine")]
    readonly property var drawings: ["letter", "shield", "star", "bolt", "heart", "controller"]
    readonly property var drawingNames: [qsTr("Nickname initial"), qsTr("Shield"), qsTr("Star"), qsTr("Bolt"), qsTr("Heart"), qsTr("Controller")]

    Item {
        width: parent.width; height: 150
        Avatar { x: 16; y: 10; size: 128; round: false }
    }
    SettingRow {
        objectName: "row_iconColor"
        label: qsTr("Icon color")
        value: { const i = sectionItem.colors.indexOf(String(User.iconColor).toUpperCase()); return i >= 0 ? sectionItem.colorNames[i] : "" }
        onConfirmed: sectionItem.view.choose(label, sectionItem.colorNames, sectionItem.colors.indexOf(String(User.iconColor).toUpperCase()),
                                          (i) => User.iconColor = sectionItem.colors[i])
    }
    SettingRow {
        objectName: "row_iconDrawing"
        label: qsTr("Drawing")
        value: { const i = sectionItem.drawings.indexOf(User.iconDrawing); return i >= 0 ? sectionItem.drawingNames[i] : "" }
        onConfirmed: sectionItem.view.choose(label, sectionItem.drawingNames, sectionItem.drawings.indexOf(User.iconDrawing),
                                          (i) => User.iconDrawing = sectionItem.drawings[i])
    }
}
