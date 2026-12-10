// Choice row tied to a preference (Settings): A opens the panel with the
// options; the value shown is the label of the current option.
import QtQuick
import Lobby.Shell

SettingRow {
    id: row
    property string key: ""
    property var options: []     // labels
    property var values: []    // stored values, in the same order
    property string panelNote: ""
    property var view: null

    readonly property int idx: values.indexOf(Settings.value(key, Settings.revision))
    value: idx >= 0 ? options[idx] : ""
    onConfirmed: view.choose(label, options, Math.max(0, idx),
                                (i) => Settings.set(key, values[i]), panelNote)
}
