import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    SettingRow {
        label: "Configurar o controle parental"
        note: "Restrinja quais jogos e apps podem ser abertos neste aparelho."
        onConfirmed: sectionItem.view.notify("O controle parental vai funcionar junto com a biblioteca de jogos, que ainda está sendo feita.")
    }
}
