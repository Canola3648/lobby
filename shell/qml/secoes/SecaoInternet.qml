// Configurações > Internet: "Configurações de internet" (redes registradas e
// encontradas), "Testar conexão" e o estado da conexão em tabela.
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property string conexao: EstadoSistema.rede === EstadoSistema.Cabo ? "Conexão por cabo"
                                    : EstadoSistema.rede === EstadoSistema.Wifi ? "Conexão por rede Wi-Fi" : "Sem conexão"
    property string redeEscolhida: ""

    function iconeSinal(sinal) {
        const base = "qrc:/lblaunch/icones/"
        return base + (sinal >= 67 ? "wifi-3.svg" : sinal >= 34 ? "wifi-2.svg" : sinal > 0 ? "wifi-1.svg" : "wifi-0.svg")
    }

    function escolherRede(r) {
        if (Redes.conectando) return
        if (r.conectada) {
            tela.escolher(r.ssid, ["Desconectar", "Esquecer esta rede"], -1, (i) => {
                if (i === 0) Redes.desconectar()
                else tela.confirmar("Esquecer a rede " + r.ssid + "?", "Esquecer", () => Redes.esquecer(r.ssid))
            })
        } else if (r.salva) {
            const perto = r.emAlcance !== false
            tela.escolher(r.ssid, perto ? ["Conectar a esta rede", "Esquecer esta rede"] : ["Esquecer esta rede"], -1, (i) => {
                if (perto && i === 0) Redes.conectar(r.ssid, "")
                else tela.confirmar("Esquecer a rede " + r.ssid + "?", "Esquecer", () => Redes.esquecer(r.ssid))
            }, perto ? "" : "Esta rede não está ao alcance agora.")
        } else if (!r.suportada) {
            tela.avisar("Redes " + r.seguranca + " ainda não são suportadas pelo Lobby.")
        } else if (!r.protegida) {
            Redes.conectar(r.ssid, "")
        } else {
            // Senha pelo teclado na tela; OK conecta.
            redeEscolhida = r.ssid
            campoSenhaRede.texto = ""
            Teclado.abrir(campoSenhaRede)
        }
    }

    // Campo invisível que o teclado na tela edita (a senha nunca aparece na lista).
    CampoTexto {
        id: campoSenhaRede
        objectName: "campoSenhaRede"
        visible: false
        senha: true
        maximo: 63
        pergunta: secao.redeEscolhida + "\nInsira a senha."
        onEditado: if (texto !== "") { Redes.conectar(secao.redeEscolhida, texto); texto = "" }
    }

    LinhaConfiguracao {
        objectName: "linha_configInternet"
        rotulo: "Configurações de internet"
        onConfirmado: { Redes.procurar(); secao.tela.abrirSubtela(rotulo, wifi) }
    }
    LinhaConfiguracao {
        objectName: "linha_testar"
        rotulo: "Testar conexão"
        onConfirmado: { TesteConexao.iniciar(); secao.tela.abrirSubtela("Teste de conexão", teste) }
    }
    Connections {
        target: Redes
        function onConexaoConcluida(ok, mensagem) { secao.tela.avisar(mensagem) }
    }

    Item { width: 1; height: 22 }
    // O bloco inteiro pode ser selecionado: assim o controle rola até o fim
    // da tabela (só leitura, A não faz nada).
    AreaFocavel {
        id: estado
        objectName: "estadoConexao"
        width: parent.width
        height: tabela.height
        Column {
            id: tabela
            width: parent.width
            LinhaTabela {
                objectName: "info_conexao"
                titulo: true
                sombreada: true
                rotulo: "Estado da conexão"
                valor: secao.conexao
            }
            Column {
                x: 40; width: parent.width - 40
                readonly property bool wifi: EstadoSistema.rede === EstadoSistema.Wifi
                readonly property var dados: [
                    { r: "Endereço MAC", v: Internet.enderecoMac },
                    { r: "Rede sem fio", v: wifi ? EstadoSistema.nomeRede : "" },
                    { r: "Segurança", v: wifi ? Redes.segurancaAtual : "" },
                    { r: "Banda de frequência", v: wifi ? (Redes.detalhesWifi.banda ?? "") : "" },
                    { r: "Canal", v: wifi && Redes.detalhesWifi.canal ? String(Redes.detalhesWifi.canal) : "" },
                    { r: "Intensidade do sinal", v: wifi && Redes.detalhesWifi.sinal !== undefined ? "sinal" : "" },
                    { r: "Endereço IP", v: Internet.enderecoIp },
                    { r: "Máscara de sub-rede", v: Internet.mascara },
                    { r: "Gateway", v: Internet.gateway },
                    { r: "DNS primário", v: Internet.dnsPrimario },
                    { r: "DNS secundário", v: Internet.dnsSecundario }
                ].filter(d => d.v !== "")
                Repeater {
                    model: parent.dados
                    LinhaTabela {
                        required property var modelData
                        required property int index
                        objectName: "info_" + modelData.r
                        sombreada: index % 2 === 0
                        rotulo: modelData.r
                        valor: modelData.v === "sinal" ? "" : modelData.v
                        icone: modelData.v === "sinal" ? secao.iconeSinal(Redes.detalhesWifi.sinal) : ""
                    }
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            visible: estado.selecionado
            border { color: Theme.destaque; width: 3 }
        }
    }

    // Uma rede na lista: ícones de sinal e cadeado; o círculo com o visto,
    // fora da linha, marca a rede em uso.
    component LinhaRede: Item {
        id: item
        property var rede: ({})
        property bool cabo: false
        property bool emUso: cabo ? EstadoSistema.rede === EstadoSistema.Cabo : rede.conectada === true
        signal escolhida()
        width: parent ? parent.width : 920
        height: linhaRede.height
        LinhaConfiguracao {
            id: linhaRede
            objectName: item.cabo ? "rede_cabo" : "rede_" + item.rede.ssid
            width: parent.width - 64
            estilo: "subtela"
            rotulo: item.cabo ? "Conexão por cabo" : item.rede.ssid
            habilitado: !Redes.conectando
            onConfirmado: item.escolhida()
            Row {
                visible: !item.cabo
                spacing: 16
                Icone {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: item.rede.emAlcance !== false
                    width: 26; height: 21
                    sourceSize: Qt.size(52, 42)
                    source: secao.iconeSinal(item.rede.sinal ?? 0)
                }
                Icone {
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: item.rede.protegida === true ? 1 : 0 // guarda o lugar: os ícones de sinal ficam alinhados
                    width: 17; height: 21
                    sourceSize: Qt.size(34, 42)
                    source: "qrc:/lblaunch/icones/cadeado.svg"
                }
            }
        }
        Rectangle {
            objectName: "emUso"
            visible: item.emUso
            x: linhaRede.width + 20; anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 30; radius: 15
            color: Theme.destaque
            Text {
                anchors.centerIn: parent
                text: "✓"
                color: Theme.fundo
                font { pixelSize: 18; weight: Font.Bold }
            }
        }
    }

    // Configurações de internet: redes registradas (salvas) e encontradas.
    Component {
        id: wifi
        Column {
            id: listaWifi
            readonly property var dicas: Redes.wifiDisponivel
                ? [{ botao: "Y", texto: "Atualizar" }, { botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
                : [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
            function acionar(acao) {
                if (acao !== Entrada.AcaoY || !Redes.wifiDisponivel) return false
                Redes.procurar()
                return true
            }
            readonly property var encontradas: Redes.wifiLigado ? Redes.redes.filter(r => !r.salva) : []

            Mensagem {
                visible: !Redes.wifiDisponivel || !Redes.wifiLigado
                texto: !Redes.wifiDisponivel
                       ? "Nenhuma placa Wi-Fi foi encontrada. A conexão por cabo é configurada sozinha ao ligar o cabo."
                       : "O Wi-Fi está desligado (modo avião)."
            }
            LinhaConfiguracao {
                visible: Redes.wifiDisponivel && !Redes.wifiLigado
                width: parent.width - 64
                estilo: "subtela"
                rotulo: "Ligar o Wi-Fi"
                onConfirmado: Redes.ligarWifi(true)
            }
            TituloGrupo { texto: "Redes registradas" }
            Repeater {
                model: Redes.wifiLigado ? Redes.registradas : []
                LinhaRede {
                    required property var modelData
                    rede: modelData
                    onEscolhida: secao.escolherRede(modelData)
                }
            }
            LinhaRede {
                cabo: true
                onEscolhida: secao.tela.avisar(EstadoSistema.rede === EstadoSistema.Cabo
                    ? "Conectado por cabo. A conexão por cabo é configurada sozinha."
                    : "Nenhum cabo de rede conectado. Ao ligar o cabo, a conexão é configurada sozinha.")
            }
            Item { width: 1; height: 18; visible: Redes.wifiDisponivel && Redes.wifiLigado }
            TituloGrupo { visible: Redes.wifiDisponivel && Redes.wifiLigado; texto: "Redes encontradas" }
            Repeater {
                model: listaWifi.encontradas
                LinhaRede {
                    required property var modelData
                    rede: modelData
                    onEscolhida: secao.escolherRede(modelData)
                }
            }
            Text {
                visible: Redes.wifiDisponivel && Redes.wifiLigado && listaWifi.encontradas.length === 0
                x: 18; height: 56
                verticalAlignment: Text.AlignVCenter
                text: "Procurando redes..."
                color: Theme.textoSecundario
                font.pixelSize: 17
            }
        }
    }

    // Teste de conexão: etapas em tabela, com o indicador enquanto mede.
    Component {
        id: teste
        Column {
            readonly property var dicas: [{ botao: "B", texto: "Voltar" }]
            Component.onDestruction: TesteConexao.cancelar()
            Item { width: 1; height: 36 }
            Text {
                objectName: "estadoTeste"
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: TesteConexao.concluido ? "O teste de conexão foi concluído."
                                             : "Testando a conexão...\nAguarde."
                color: TesteConexao.concluido ? Theme.destaque : Theme.texto
                font.pixelSize: 24
                lineHeight: 1.2
            }
            Item { width: 1; height: 44 }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 700
                readonly property var linhas: [
                    { r: "Rede", v: EstadoSistema.rede === EstadoSistema.Wifi ? EstadoSistema.nomeRede
                                  : EstadoSistema.rede === EstadoSistema.Cabo ? "Conexão por cabo" : "-" },
                    { r: "Conexão com a internet", v: TesteConexao.conexao },
                    { r: "Endereço IP global", v: TesteConexao.ipGlobal },
                    { r: "Tipo de NAT", v: TesteConexao.tipoNat },
                    { r: "Velocidade de download", v: TesteConexao.download },
                    { r: "Velocidade de envio", v: TesteConexao.envio }
                ]
                Repeater {
                    model: parent.linhas
                    LinhaTabela {
                        required property var modelData
                        required property int index
                        objectName: "teste_" + index
                        sombreada: index % 2 === 0
                        rotulo: modelData.r
                        valor: modelData.v
                        carregando: modelData.v === "" && TesteConexao.rodando
                    }
                }
            }
            Item { width: 1; height: 30 }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "Downloads em andamento podem deixar o resultado mais lento."
                color: Theme.textoSecundario
                font.pixelSize: 16
            }
        }
    }
}
