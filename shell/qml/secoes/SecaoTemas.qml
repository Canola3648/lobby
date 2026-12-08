import QtQuick
import Aspis.Shell

Column {
    property var tela
    LinhaConfiguracao {
        objectName: "tema_claro"
        rotulo: "Claro"
        valor: Configuracoes.temaClaro ? "Ativo" : ""
        onConfirmado: Configuracoes.definir("tema", "claro")
    }
    LinhaConfiguracao {
        objectName: "tema_escuro"
        rotulo: "Escuro"
        valor: Configuracoes.temaClaro ? "" : "Ativo"
        onConfirmado: Configuracoes.definir("tema", "escuro")
    }
}
