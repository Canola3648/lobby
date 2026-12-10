import QtQuick
import Lobby.Shell

Column {
    property var view
    SettingRow {
        objectName: "theme_light"
        label: qsTr("Light")
        value: Settings.lightTheme ? qsTr("Active") : ""
        onConfirmed: Settings.set("theme", "isLight")
    }
    SettingRow {
        objectName: "theme_dark"
        label: qsTr("Dark")
        value: Settings.lightTheme ? "" : qsTr("Active")
        onConfirmed: Settings.set("theme", "dark")
    }
}
