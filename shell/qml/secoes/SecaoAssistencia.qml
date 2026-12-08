import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    LinhaConfiguracao {
        objectName: "linha_saude"
        rotulo: "Informações sobre saúde e segurança"
        onConfirmado: secao.tela.abrirSubtela(rotulo, saude)
    }
    LinhaConfiguracao {
        objectName: "linha_erros"
        rotulo: "Histórico de erros"
        onConfirmado: secao.tela.abrirSubtela(rotulo, erros)
    }

    Component {
        id: saude
        Column {
            spacing: 18
            Repeater {
                model: [
                    "Faça uma pausa de 10 a 15 minutos a cada hora de jogo, mesmo que não sinta necessidade.",
                    "Jogue num ambiente bem iluminado e mantenha uma distância confortável da tela.",
                    "Se sentir cansaço, dor nas mãos, nos pulsos ou nos olhos, tontura ou enjoo, pare de jogar e descanse.",
                    "Algumas pessoas podem ter convulsões ao ver luzes piscando. Se você ou alguém da família tem histórico de epilepsia, procure um médico antes de jogar.",
                    "Use fones de ouvido em volume moderado para proteger a audição."
                ]
                Text {
                    required property string modelData
                    width: 920
                    text: modelData
                    color: Theme.texto
                    font.pixelSize: 18
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
            }
            // Precisa de um item selecionável para a página ter foco.
            LinhaConfiguracao { estilo: "subtela"; rotulo: "Entendi"; onConfirmado: secao.tela.fecharSubtela() }
        }
    }
    Component {
        id: erros
        Column {
            readonly property var lista: Configuracoes.historicoDeErros()
            Mensagem {
                visible: parent.lista.length === 0
                texto: "Nenhum erro registrado."
            }
            Repeater {
                model: parent.lista
                LinhaConfiguracao {
                    required property string modelData
                    estilo: "subtela"
                    rotulo: modelData
                    onConfirmado: secao.tela.avisar(modelData)
                }
            }
        }
    }
}
