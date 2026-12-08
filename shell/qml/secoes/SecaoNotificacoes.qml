import QtQuick
import Lobby.Shell

Column {
    property var tela
    LinhaSimNao { rotulo: "Notificações de downloads concluídos"; chave: "notificacoes/downloads" }
    LinhaSimNao { rotulo: "Notificações de amigos"; chave: "notificacoes/amigos" }
    LinhaSimNao { rotulo: "Notificações do Serviço online"; chave: "notificacoes/online" }
    LinhaSimNao { objectName: "linha_somNotificacoes"; rotulo: "Som das notificações"; chave: "notificacoes/som" }
}
