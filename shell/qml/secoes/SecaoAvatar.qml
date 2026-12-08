import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property var cores: ["#E0683A", "#2F5FD0", "#7A44C9", "#1C7F72", "#B83A3A", "#9A6A12", "#3E6B3A", "#8A3B5C"]
    readonly property var nomesCores: ["Laranja", "Azul", "Roxo", "Verde-azulado", "Vermelho", "Mostarda", "Verde", "Vinho"]
    readonly property var desenhos: ["letra", "escudo", "estrela", "raio", "coracao", "controle"]
    readonly property var nomesDesenhos: ["Inicial do apelido", "Escudo", "Estrela", "Raio", "Coração", "Controle"]

    Item {
        width: parent.width; height: 150
        Avatar { x: 16; y: 10; tamanho: 128; redondo: false }
    }
    LinhaConfiguracao {
        objectName: "linha_corIcone"
        rotulo: "Cor do ícone"
        valor: { const i = secao.cores.indexOf(String(Usuario.corIcone).toUpperCase()); return i >= 0 ? secao.nomesCores[i] : "" }
        onConfirmado: secao.tela.escolher(rotulo, secao.nomesCores, secao.cores.indexOf(String(Usuario.corIcone).toUpperCase()),
                                          (i) => Usuario.corIcone = secao.cores[i])
    }
    LinhaConfiguracao {
        objectName: "linha_desenhoIcone"
        rotulo: "Desenho"
        valor: { const i = secao.desenhos.indexOf(Usuario.desenhoIcone); return i >= 0 ? secao.nomesDesenhos[i] : "" }
        onConfirmado: secao.tela.escolher(rotulo, secao.nomesDesenhos, secao.desenhos.indexOf(Usuario.desenhoIcone),
                                          (i) => Usuario.desenhoIcone = secao.desenhos[i])
    }
}
