// Perfil: ícone (com lápis), apelido, estado, ID do usuário e histórico de jogo.
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela

    function duracao(s) {
        if (s < 60) return "Jogou por menos de 1 minuto."
        if (s < 3600) { const m = Math.floor(s / 60); return "Jogou por " + m + (m === 1 ? " minuto." : " minutos.") }
        const h = Math.floor(s / 3600)
        return "Jogou por pelo menos " + h + (h === 1 ? " hora." : " horas.")
    }

    Item {
        width: parent.width; height: 170 + 28
        AreaFocavel {
            id: icone
            objectName: "editarIcone"
            width: 170; height: 170
            onConfirmado: secao.tela.abrirSubtela("Editar ícone", editarIcone)
            Avatar { tamanho: 170; redondo: false }
            Rectangle {
                anchors.fill: parent
                color: "transparent"
                border { color: icone.selecionado ? Theme.destaque : "transparent"; width: 3 }
            }
            Rectangle {
                anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
                width: 36; height: 36; radius: 18
                color: Theme.painel
                border { color: Theme.texto; width: 2 }
                Text { anchors.centerIn: parent; text: "✎"; color: Theme.texto; font.pixelSize: 18 }
            }
        }
        Column {
            x: 170 + 28; width: parent.width - x
            AreaFocavel {
                id: apelido
                objectName: "editarApelido"
                width: parent.width; height: 64
                onConfirmado: secao.tela.abrirSubtela("Apelido", editarApelido)
                Rectangle {
                    anchors.fill: parent
                    color: Theme.selecionado
                    border { color: apelido.selecionado ? Theme.destaque : Theme.linha; width: apelido.selecionado ? 3 : 1 }
                }
                Text {
                    objectName: "apelido"
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - 60
                    text: Usuario.apelido
                    color: Theme.texto
                    font { pixelSize: 28; weight: Font.Medium }
                    elide: Text.ElideRight
                }
                Text { anchors { right: parent.right; rightMargin: 18; verticalCenter: parent.verticalCenter } text: "✎"; color: Theme.texto; font.pixelSize: 20 }
            }
            AreaFocavel {
                id: linhaOnline
                objectName: "linhaOnline"
                width: parent.width; height: 56
                // Desconectado: A pede a senha para entrar.
                onConfirmado: if (Social.estado === "trancado") Social.pedirEntrada()
                Rectangle {
                    anchors.fill: parent
                    visible: linhaOnline.selecionado
                    color: Theme.selecionado
                    border { color: Theme.destaque; width: 3 }
                }
                // Estado no Serviço online (TermChat): ponto verde quando online.
                Rectangle {
                    id: pontoOnline
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    width: 12; height: 12; radius: 6
                    color: Social.estado === "online" ? Theme.destaque : "transparent"
                    border { color: Social.estado === "online" ? Theme.destaque : Theme.textoSuave; width: 2 }
                }
                Text {
                    objectName: "estadoOnline"
                    anchors { left: pontoOnline.right; leftMargin: 10; verticalCenter: parent.verticalCenter }
                    text: Social.textoEstado
                    color: Social.estado === "online" ? Theme.texto : Theme.textoSuave
                    font.pixelSize: 18
                }
                Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
            }
            Text {
                objectName: "idUsuario"
                x: 18; topPadding: 14
                textFormat: Text.StyledText
                text: "ID do usuário: <font size=\"4\" color=\"" + Theme.texto + "\">" + Usuario.idUsuario + "</font>"
                color: Theme.textoSuave
                font.pixelSize: 15
            }
        }
    }
    TituloGrupo { texto: "Histórico de jogo" }
    Repeater {
        id: historico
        model: Biblioteca.historico(Biblioteca.revisaoHistorico)
        Item {
            required property var modelData
            width: secao.width; height: 74
            Rectangle {
                id: miniatura
                y: 11; width: 52; height: 52
                color: modelData.cor
                Image {
                    anchors.fill: parent; anchors.margins: 6
                    visible: modelData.icone !== ""
                    source: modelData.icone
                    sourceSize: Qt.size(104, 104)
                    fillMode: Image.PreserveAspectFit
                }
            }
            Column {
                anchors { left: miniatura.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                Text { text: modelData.nome; color: Theme.texto; font.pixelSize: 17 }
                Text { objectName: "tempoJogado"; text: secao.duracao(modelData.segundos); color: Theme.textoSecundario; font.pixelSize: 13 }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linhaFraca }
        }
    }
    Text {
        objectName: "semHistorico"
        visible: historico.count === 0
        topPadding: 16
        text: "Nenhum histórico de jogo."
        color: Theme.textoSecundario
        font.pixelSize: 15
    }

    Component { id: editarApelido; EditarApelido { tela: secao.tela } }
    Component { id: editarIcone; SecaoAvatar { tela: secao.tela } }
}
