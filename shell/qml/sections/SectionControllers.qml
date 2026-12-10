import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    YesNoRow { objectName: "row_vibration"; label: "Vibração dos controles"; key: "controllers/vibration" }
    SettingRow {
        objectName: "row_testInput"
        label: "Testar dispositivos de entrada"
        note: "Confira os botões e os direcionais de cada controle, do teclado e do mouse."
        onConfirmed: sectionItem.view.testInput()
    }
    SettingRow {
        visible: Bluetooth.isAvailable
        label: "Dessincronizar controles"
        note: "Esquece todos os controles sem fio pareados por Bluetooth."
        onConfirmed: sectionItem.view.confirm("Todos os controles sem fio serão dessincronizados.\nPara usá-los de novo, será preciso parear outra vez.",
                                           "Dessincronizar", () => {
            const n = Bluetooth.forgetControllers()
            sectionItem.view.notify(n === 0 ? "Nenhum controle pareado." : n === 1 ? "1 controle dessincronizado." : n + " controles dessincronizados.")
        })
    }
    SettingRow {
        objectName: "row_advanced"
        label: "Opções avançadas"
        onConfirmed: sectionItem.view.openSubscreen("Opções avançadas", advanced)
    }
    Component {
        id: advanced
        Column {
            PreferenceRow {
                objectName: "row_layout"
                rowStyle: "subscreen"
                view: sectionItem.view
                label: "Botão de confirmar"
                key: "controllers/layout"
                options: ["Automático", "Botão de baixo", "Botão da direita"]
                values: [0, 1, 2]
                panelNote: "No automático, controles Nintendo confirmam no botão da direita e os outros no de baixo."
            }
            Text {
                width: parent.width
                topPadding: 8; leftPadding: 18; rightPadding: 18
                text: "Use só se um controle for reconhecido errado. No automático, controles Nintendo confirmam no botão da direita e os outros no de baixo."
                color: Theme.secondaryText
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }
        }
    }
}
