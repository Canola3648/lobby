import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    SettingRow {
        objectName: "row_health"
        label: "Informações sobre saúde e segurança"
        onConfirmed: sectionItem.view.openSubscreen(label, health)
    }
    SettingRow {
        objectName: "row_errors"
        label: "Histórico de erros"
        onConfirmed: sectionItem.view.openSubscreen(label, errors)
    }

    Component {
        id: health
        Column {
            spacing: 18
            Repeater {
                model: [
                    "Faça uma pausa de 10 a 15 minutos a cada hora de jogo, mesmo que não sinta necessidade.",
                    "Jogue num ambiente bem iluminado e mantenha uma distância confortável da tela.",
                    "Se sentir cansaço, dor nas mãos, nos pulsos ou nos olhos, tontura ou enjoo, pare de jogar e descanse.",
                    "Algumas pessoas podem ter convulsões ao ver luzes piscando. Se você ou alguém da família tem histórico de epilepsia, procure um médico antes de jogar.",
                    "Use fones de ouvido em volume moderado para proteger a audição."
                ]
                Text {
                    required property string modelData
                    width: 920
                    text: modelData
                    color: Theme.text
                    font.pixelSize: 18
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
            }
            // Precisa de um item selecionável para a página ter foco.
            SettingRow { rowStyle: "subscreen"; label: "Entendi"; onConfirmed: sectionItem.view.closeSubscreen() }
        }
    }
    Component {
        id: errors
        Column {
            readonly property var list: Settings.errorsHistory()
            Message {
                visible: parent.list.length === 0
                caption: "Nenhum erro registrado."
            }
            Repeater {
                model: parent.list
                SettingRow {
                    required property string modelData
                    rowStyle: "subscreen"
                    label: modelData
                    onConfirmed: sectionItem.view.notify(modelData)
                }
            }
        }
    }
}
