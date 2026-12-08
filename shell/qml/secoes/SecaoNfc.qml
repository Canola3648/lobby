import QtQuick
import Lobby.Shell

Column {
    property var tela
    readonly property bool temLeitor: Configuracoes.existe("/sys/class/nfc")
    Mensagem {
        objectName: "mensagemNfc"
        texto: parent.temLeitor ? "Leitor NFC encontrado. O registro de figuras chega com os jogos compatíveis."
                                : "Nenhum leitor NFC foi encontrado neste aparelho."
    }
}
