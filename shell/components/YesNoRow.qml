// Linha Sim/Não ligada a uma preferência (Configuracoes). A inverte.
import QtQuick
import Lobby.Shell

SettingRow {
    property string key: ""
    value: Settings.value(key, Settings.revision) ? qsTr("Yes") : qsTr("No")
    onConfirmed: Settings.set(key, !Settings.value(key))
}
