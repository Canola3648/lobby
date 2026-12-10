// Yes/No row tied to a preference (Settings). A toggles it.
import QtQuick
import Lobby.Shell

SettingRow {
    property string key: ""
    value: Settings.value(key, Settings.revision) ? qsTr("Yes") : qsTr("No")
    onConfirmed: Settings.set(key, !Settings.value(key))
}
