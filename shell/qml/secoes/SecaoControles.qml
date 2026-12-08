import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    LinhaSimNao { objectName: "linha_vibracao"; rotulo: "Vibração dos controles"; chave: "controles/vibracao" }
    LinhaConfiguracao {
        objectName: "linha_testarEntrada"
        rotulo: "Testar dispositivos de entrada"
        nota: "Confira os botões e os direcionais de cada controle, do teclado e do mouse."
        onConfirmado: secao.tela.testarEntrada()
    }
    LinhaConfiguracao {
        visible: Bluetooth.disponivel
        rotulo: "Dessincronizar controles"
        nota: "Esquece todos os controles sem fio pareados por Bluetooth."
        onConfirmado: secao.tela.confirmar("Todos os controles sem fio serão dessincronizados.\nPara usá-los de novo, será preciso parear outra vez.",
                                           "Dessincronizar", () => {
            const n = Bluetooth.esquecerControles()
            secao.tela.avisar(n === 0 ? "Nenhum controle pareado." : n === 1 ? "1 controle dessincronizado." : n + " controles dessincronizados.")
        })
    }
    LinhaConfiguracao {
        objectName: "linha_avancado"
        rotulo: "Opções avançadas"
        onConfirmado: secao.tela.abrirSubtela("Opções avançadas", avancado)
    }
    Component {
        id: avancado
        Column {
            LinhaPreferencia {
                objectName: "linha_layout"
                estilo: "subtela"
                tela: secao.tela
                rotulo: "Botão de confirmar"
                chave: "controles/layout"
                opcoes: ["Automático", "Botão de baixo", "Botão da direita"]
                valores: [0, 1, 2]
                notaPainel: "No automático, controles Nintendo confirmam no botão da direita e os outros no de baixo."
            }
            Text {
                width: parent.width
                topPadding: 8; leftPadding: 18; rightPadding: 18
                text: "Use só se um controle for reconhecido errado. No automático, controles Nintendo confirmam no botão da direita e os outros no de baixo."
                color: Theme.textoSecundario
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }
        }
    }
}
