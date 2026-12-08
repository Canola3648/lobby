// Linha de escolha ligada a uma preferência (Configuracoes): A abre o painel
// com as opções; o valor mostrado é o rótulo da opção atual.
import QtQuick
import Aspis.Shell

LinhaConfiguracao {
    id: linha
    property string chave: ""
    property var opcoes: []     // rótulos
    property var valores: []    // valores guardados, na mesma ordem
    property string notaPainel: ""
    property var tela: null

    readonly property int indice: valores.indexOf(Configuracoes.valor(chave, Configuracoes.revisao))
    valor: indice >= 0 ? opcoes[indice] : ""
    onConfirmado: tela.escolher(rotulo, opcoes, Math.max(0, indice),
                                (i) => Configuracoes.definir(chave, valores[i]), notaPainel)
}
