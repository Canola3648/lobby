// Linha de escolha ligada a uma preferência (Configuracoes): A abre o painel
// com as opções; o valor mostrado é o rótulo da opção atual.
import QtQuick
import Lobby.Shell

SettingRow {
    id: row
    property string key: ""
    property var options: []     // rótulos
    property var values: []    // valores guardados, na mesma ordem
    property string panelNote: ""
    property var view: null

    readonly property int idx: values.indexOf(Settings.value(key, Settings.revision))
    value: idx >= 0 ? options[idx] : ""
    onConfirmed: view.choose(label, options, Math.max(0, idx),
                                (i) => Settings.set(key, values[i]), panelNote)
}
