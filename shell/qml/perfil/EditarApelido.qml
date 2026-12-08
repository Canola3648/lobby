// Subtela do apelido (Página do usuário).
import QtQuick
import Lobby.Shell

Column {
    id: pagina
    property var tela
    spacing: 18
    CampoTexto {
        id: campo
        objectName: "campoApelido"
        width: parent.width
        rotulo: "Apelido"
        texto: Usuario.apelido
        maximo: 20
        pergunta: "Insira o apelido."
    }
    BotaoDialogo {
        objectName: "salvarApelido"
        width: 280
        principal: true
        texto: "Salvar"
        habilitado: campo.texto.trim() !== ""
        onConfirmado: { Usuario.apelido = campo.texto.trim(); pagina.tela.fecharSubtela() }
    }
}
