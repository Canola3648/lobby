import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    PreferenceRow {
        objectName: "row_automaticSleep"
        view: sectionItem.view
        label: "Automático"
        key: "sleep/automatic"
        options: ["1 minuto", "3 minutos", "5 minutos", "10 minutos", "30 minutos", "1 hora", "Nunca"]
        values: [1, 3, 5, 10, 30, 60, 0]
        panelNote: "Tempo sem uso até o modo repouso ser ativado."
    }
    YesNoRow {
        label: "Suspender ao reproduzir conteúdo"
        key: "sleep/duringMedia"
        note: "Evita que o modo repouso automático seja ativado durante vídeos. O aparelho entrará em repouso depois de quatro horas."
    }
    YesNoRow {
        visible: SystemState.batteryPresent
        label: "Sair se o carregador for desconectado"
        key: "sleep/charger"
    }
}
