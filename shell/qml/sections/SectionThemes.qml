import QtQuick
import Lobby.Shell

Column {
    property var view
    SettingRow {
        objectName: "theme_light"
        label: "Claro"
        value: Settings.lightTheme ? "Ativo" : ""
        onConfirmed: Settings.set("theme", "isLight")
    }
    SettingRow {
        objectName: "theme_dark"
        label: "Escuro"
        value: Settings.lightTheme ? "" : "Ativo"
        onConfirmed: Settings.set("theme", "dark")
    }
}
