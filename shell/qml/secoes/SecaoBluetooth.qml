import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property var pareados: Bluetooth.dispositivos.filter(d => d.pareado && d.tipo === "audio")

    function acoes(d) {
        const opcoes = [d.conectado ? "Desconectar" : "Conectar", "Esquecer este dispositivo"]
        tela.escolher(d.nome, opcoes, -1, (i) => {
            if (i === 0) d.conectado ? Bluetooth.desconectar(d.caminho) : Bluetooth.conectar(d.caminho)
            else tela.confirmar("Esquecer " + d.nome + "?\nPara usar de novo, será preciso parear outra vez.", "Esquecer",
                                () => Bluetooth.esquecer(d.caminho))
        })
    }
    Connections {
        target: Bluetooth
        function onOperacaoConcluida(ok, mensagem) { if (!ok) secao.tela.avisar(mensagem) }
    }

    Mensagem {
        visible: !Bluetooth.disponivel
        texto: "Nenhum adaptador Bluetooth foi encontrado neste aparelho."
    }
    LinhaConfiguracao {
        visible: Bluetooth.disponivel
        rotulo: "Bluetooth"
        valor: Bluetooth.ligado ? "Sim" : "Não"
        onConfirmado: Bluetooth.ligar(!Bluetooth.ligado)
    }
    LinhaConfiguracao {
        visible: Bluetooth.disponivel
        rotulo: "Sincronizar dispositivo"
        nota: "Coloque o fone ou a caixa de som no modo de pareamento. É possível usar o áudio Bluetooth junto com controles sem fio. Microfones Bluetooth não são suportados."
        onConfirmado: { Bluetooth.procurar(); secao.tela.abrirSubtela("Sincronizar dispositivo", busca) }
    }
    TituloGrupo { visible: Bluetooth.disponivel && secao.pareados.length > 0; texto: "Dispositivos pareados" }
    Repeater {
        model: Bluetooth.disponivel ? secao.pareados : []
        LinhaConfiguracao {
            required property var modelData
            rotulo: modelData.nome
            valor: Bluetooth.ocupado ? "..." : modelData.conectado ? "Conectado" : ""
            onConfirmado: secao.acoes(modelData)
        }
    }

    Component {
        id: busca
        Column {
            readonly property var achados: Bluetooth.dispositivos.filter(d => !d.pareado && d.tipo === "audio")
            Component.onDestruction: Bluetooth.pararDeProcurar()
            Connections {
                target: Bluetooth
                function onOperacaoConcluida(ok, mensagem) { if (ok) secao.tela.fecharSubtela() }
            }
            Text {
                width: parent.width; height: 44
                leftPadding: 18
                verticalAlignment: Text.AlignVCenter
                text: Bluetooth.ocupado ? "Conectando..." : Bluetooth.procurando ? "Procurando dispositivos..." : "Busca encerrada."
                color: Theme.textoSuave
                font.pixelSize: 16
            }
            Repeater {
                model: parent.achados
                LinhaConfiguracao {
                    required property var modelData
                    estilo: "subtela"
                    rotulo: modelData.nome
                    habilitado: !Bluetooth.ocupado
                    onConfirmado: Bluetooth.conectar(modelData.caminho)
                }
            }
            LinhaConfiguracao {
                estilo: "subtela"
                rotulo: "Procurar de novo"
                visible: !Bluetooth.procurando
                onConfirmado: Bluetooth.procurar()
            }
        }
    }
}
