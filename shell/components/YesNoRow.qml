// Linha Sim/Não ligada a uma preferência (Configuracoes). A inverte.
import QtQuick
import Lobby.Shell

SettingRow {
    property string key: ""
    value: Settings.value(key, Settings.revision) ? "Sim" : "Não"
    onConfirmed: Settings.set(key, !Settings.value(key))
}
