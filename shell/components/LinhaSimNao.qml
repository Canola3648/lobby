// Linha Sim/Não ligada a uma preferência (Configuracoes). A inverte.
import QtQuick
import Aspis.Shell

LinhaConfiguracao {
    property string chave: ""
    valor: Configuracoes.valor(chave, Configuracoes.revisao) ? "Sim" : "Não"
    onConfirmado: Configuracoes.definir(chave, !Configuracoes.valor(chave))
}
