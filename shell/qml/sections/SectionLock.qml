import QtQuick
import Lobby.Shell

Column {
    property var view
    YesNoRow {
        objectName: "row_sleepLock"
        label: "Bloquear no modo repouso"
        key: "lock/onSleep"
        note: "Bloqueia a tela para que seja necessário apertar três vezes o mesmo botão para sair do modo repouso."
    }
}
