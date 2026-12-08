import QtQuick
import Lobby.Shell

Column {
    property var tela
    LinhaSimNao {
        objectName: "linha_bloqueioRepouso"
        rotulo: "Bloquear no modo repouso"
        chave: "bloqueio/noRepouso"
        nota: "Bloqueia a tela para que seja necessário apertar três vezes o mesmo botão para sair do modo repouso."
    }
}
