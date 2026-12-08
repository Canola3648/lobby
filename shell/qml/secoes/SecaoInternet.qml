import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    readonly property string conexao: EstadoSistema.rede === EstadoSistema.Cabo ? "Cabo"
                                    : EstadoSistema.rede === EstadoSistema.Wifi ? "Rede Wi-Fi" : "Sem conexão"
    property string redeEscolhida: ""

    function escolherRede(r) {
        if (!r.suportada) { tela.avisar("Redes " + r.seguranca + " ainda não são suportadas pelo Aspis."); return }
        if (r.conectada) {
            tela.escolher(r.ssid, ["Desconectar", "Esquecer esta rede"], -1, (i) => {
                if (i === 0) Redes.desconectar()
                else tela.confirmar("Esquecer a rede " + r.ssid + "?", "Esquecer", () => Redes.esquecer(r.ssid))
            })
        } else if (r.salva || !r.protegida) {
            Redes.conectar(r.ssid, "")
        } else {
            redeEscolhida = r.ssid
            tela.abrirSubtela(r.ssid, senha)
        }
    }

    LinhaConfiguracao {
        objectName: "linha_configInternet"
        rotulo: "Configurações de internet"
        onConfirmado: { Redes.procurar(); secao.tela.abrirSubtela(rotulo, wifi) }
    }
    LinhaConfiguracao {
        objectName: "linha_testar"
        rotulo: "Testar conexão"
        valor: Internet.testando ? "Testando..." : ""
        onConfirmado: Internet.testarConexao()
    }
    Connections {
        target: Internet
        function onTesteConcluido(ok, mensagem) { secao.tela.avisar(mensagem) }
    }
    Connections {
        target: Redes
        function onConexaoConcluida(ok, mensagem) {
            if (ok && secao.redeEscolhida !== "") { secao.redeEscolhida = ""; secao.tela.fecharSubtela() }
            secao.tela.avisar(mensagem)
        }
    }
    TituloGrupo { texto: "Estado da conexão" }
    LinhaInformacao { objectName: "info_conexao"; rotulo: "Conexão"; valor: secao.conexao }
    LinhaInformacao {
        visible: EstadoSistema.rede === EstadoSistema.Wifi
        rotulo: "Rede sem fio"; valor: EstadoSistema.nomeRede
    }
    LinhaInformacao {
        visible: EstadoSistema.rede === EstadoSistema.Wifi && Redes.segurancaAtual !== ""
        rotulo: "Segurança"; valor: Redes.segurancaAtual
    }
    LinhaInformacao { visible: Internet.enderecoIp !== ""; rotulo: "Endereço IP"; valor: Internet.enderecoIp }
    LinhaInformacao { visible: Internet.gateway !== ""; rotulo: "Gateway"; valor: Internet.gateway }
    LinhaInformacao { visible: Internet.enderecoMac !== ""; rotulo: "Endereço MAC"; valor: Internet.enderecoMac }

    // Lista de redes Wi-Fi.
    Component {
        id: wifi
        Column {
            Mensagem {
                visible: !Redes.wifiDisponivel
                texto: "Nenhuma placa Wi-Fi foi encontrada. A conexão por cabo é configurada sozinha ao ligar o cabo."
            }
            LinhaConfiguracao {
                visible: !Redes.wifiDisponivel
                estilo: "subtela"
                rotulo: "Testar conexão"
                valor: Internet.testando ? "Testando..." : ""
                onConfirmado: Internet.testarConexao()
            }
            LinhaConfiguracao {
                visible: Redes.wifiDisponivel
                estilo: "subtela"
                rotulo: "Wi-Fi"
                valor: Redes.wifiLigado ? "Sim" : "Não"
                onConfirmado: Redes.ligarWifi(!Redes.wifiLigado)
            }
            LinhaConfiguracao {
                visible: Redes.wifiDisponivel && Redes.wifiLigado
                estilo: "subtela"
                rotulo: "Procurar redes"
                valor: Redes.conectando ? "Conectando..." : ""
                onConfirmado: Redes.procurar()
            }
            TituloGrupo { visible: Redes.wifiDisponivel && Redes.wifiLigado; texto: "Redes encontradas" }
            Repeater {
                model: Redes.wifiDisponivel && Redes.wifiLigado ? Redes.redes : []
                LinhaConfiguracao {
                    required property var modelData
                    estilo: "subtela"
                    rotulo: modelData.ssid
                    valor: (modelData.conectada ? "Conectada · " : modelData.salva ? "Salva · " : "")
                           + (modelData.protegida ? "Protegida · " : "") + "Sinal " + modelData.sinal + "%"
                    habilitado: !Redes.conectando
                    onConfirmado: secao.escolherRede(modelData)
                }
            }
        }
    }
    // Senha de uma rede nova.
    Component {
        id: senha
        Column {
            spacing: 18
            Text {
                width: parent.width
                text: "Digite a senha da rede " + secao.redeEscolhida + "."
                color: Theme.texto
                font.pixelSize: 18
                wrapMode: Text.WordWrap
            }
            CampoTexto {
                id: campoSenha
                width: parent.width
                senha: true
                maximo: 63
                pergunta: "Insira a senha da rede."
            }
            BotaoDialogo {
                width: 280
                principal: true
                texto: Redes.conectando ? "Conectando..." : "Conectar"
                habilitado: !Redes.conectando && campoSenha.texto.length > 0
                onConfirmado: Redes.conectar(secao.redeEscolhida, campoSenha.texto)
            }
        }
    }
}
