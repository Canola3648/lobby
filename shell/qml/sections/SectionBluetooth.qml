import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property var pairedDevices: Bluetooth.devices.filter(d => d.paired && d.type === "audio")

    function actions(d) {
        const options = [d.connected ? "Desconectar" : "Conectar", "Esquecer este dispositivo"]
        view.choose(d.name, options, -1, (i) => {
            if (i === 0) d.connected ? Bluetooth.disconnectFrom(d.path) : Bluetooth.connectTo(d.path)
            else view.confirm("Esquecer " + d.name + "?\nPara usar de novo, será preciso parear outra vez.", "Esquecer",
                                () => Bluetooth.forget(d.path))
        })
    }
    Connections {
        target: Bluetooth
        function onOperationDone(ok, message) { if (!ok) sectionItem.view.notify(message) }
    }

    Message {
        visible: !Bluetooth.isAvailable
        caption: "Nenhum adaptador Bluetooth foi encontrado neste aparelho."
    }
    SettingRow {
        visible: Bluetooth.isAvailable
        label: "Bluetooth"
        value: Bluetooth.isOn ? "Sim" : "Não"
        onConfirmed: Bluetooth.turnOn(!Bluetooth.isOn)
    }
    SettingRow {
        visible: Bluetooth.isAvailable
        label: "Sincronizar dispositivo"
        note: "Coloque o fone ou a caixa de som no modo de pareamento. É possível usar o áudio Bluetooth junto com controles sem fio. Microfones Bluetooth não são suportados."
        onConfirmed: { Bluetooth.search(); sectionItem.view.openSubscreen("Sincronizar dispositivo", searchPage) }
    }
    GroupTitle { visible: Bluetooth.isAvailable && sectionItem.pairedDevices.length > 0; caption: "Dispositivos pareados" }
    Repeater {
        model: Bluetooth.isAvailable ? sectionItem.pairedDevices : []
        SettingRow {
            required property var modelData
            label: modelData.name
            value: Bluetooth.busy ? "..." : modelData.connected ? "Conectado" : ""
            onConfirmed: sectionItem.actions(modelData)
        }
    }

    Component {
        id: searchPage
        Column {
            readonly property var found: Bluetooth.devices.filter(d => !d.paired && d.type === "audio")
            Component.onDestruction: Bluetooth.stopSearching()
            Connections {
                target: Bluetooth
                function onOperationDone(ok, message) { if (ok) sectionItem.view.closeSubscreen() }
            }
            Text {
                width: parent.width; height: 44
                leftPadding: 18
                verticalAlignment: Text.AlignVCenter
                text: Bluetooth.busy ? "Conectando..." : Bluetooth.searching ? "Procurando dispositivos..." : "Busca encerrada."
                color: Theme.softText
                font.pixelSize: 16
            }
            Repeater {
                model: parent.found
                SettingRow {
                    required property var modelData
                    rowStyle: "subscreen"
                    label: modelData.name
                    isEnabled: !Bluetooth.busy
                    onConfirmed: Bluetooth.connectTo(modelData.path)
                }
            }
            SettingRow {
                rowStyle: "subscreen"
                label: "Procurar de novo"
                visible: !Bluetooth.searching
                onConfirmed: Bluetooth.search()
            }
        }
    }
}
