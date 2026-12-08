// Primeiro boot (mockup PrimeiroBoot.dc.html): boas-vindas, administrador
// (só se ainda não for), perfil e "Tudo pronto". Começar vai direto à Home.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaPrimeiroBoot"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal concluido()

    // Decidido na abertura: se já é administrador, o passo some.
    readonly property bool precisaAdmin: !inicioAdmin
    property bool inicioAdmin: true
    readonly property var passos: precisaAdmin ? ["boasvindas", "admin", "perfil", "pronto"] : ["boasvindas", "perfil", "pronto"]
    property int passo: 0
    readonly property string atual: passos[passo]
    readonly property int totalPassos: passos.length - 1
    readonly property var titulos: ({ boasvindas: "Boas-vindas", admin: "Administrador", perfil: "Seu perfil", pronto: "Configuração concluída" })

    // Administrador: pendente, feito, pulado.
    property string estadoAdmin: "pendente"
    property string erroAdmin: ""

    // Perfil
    readonly property var cores: ["#E0683A", "#2F5FD0", "#7A44C9", "#1C7F72", "#B83A3A", "#9A6A12", "#3E6B3A", "#8A3B5C"]
    property int cor: Math.max(0, cores.indexOf(String(Usuario.corIcone).toUpperCase()))
    property string apelido: Usuario.apelido
    property bool trocarSenha: false
    property string erroPerfil: ""

    Component.onCompleted: {
        inicioAdmin = Usuario.administrador
        MotorFoco.escopo = tela
    }

    function avancar() {
        if (Contas.ocupado) return
        if (atual === "admin" && estadoAdmin === "pendente") return
        if (atual === "perfil") { salvarPerfil(); return }
        if (atual === "pronto") { terminar(); return }
        passo = Math.min(passos.length - 1, passo + 1)
    }
    function voltar() {
        if (Contas.ocupado || passo === 0 || atual === "pronto") return
        erroPerfil = ""
        passo -= 1
    }
    function terminar() {
        Usuario.primeiroBootConcluido = true
        concluido()
    }

    function tornarAdmin() {
        if (campoRoot.texto === "") { erroAdmin = "Digite a senha do root."; return }
        erroAdmin = ""
        Contas.tornarAdministrador(campoRoot.texto)
    }

    function salvarPerfil() {
        const nome = apelido.trim()
        const mexeuSenha = trocarSenha && (senhaAtual.texto || senhaNova.texto || senhaConfirma.texto)
        if (!nome) { erroPerfil = "Digite um apelido."; return }
        if (mexeuSenha && !senhaAtual.texto) { erroPerfil = "Digite a senha atual."; return }
        if (mexeuSenha && senhaNova.texto.length < 4) { erroPerfil = "A nova senha precisa ter pelo menos 4 caracteres."; return }
        if (mexeuSenha && senhaNova.texto !== senhaConfirma.texto) { erroPerfil = "As senhas novas não são iguais."; return }
        erroPerfil = ""
        if (mexeuSenha) { Contas.trocarSenha(senhaAtual.texto, senhaNova.texto); return }
        gravarPerfil()
    }
    function gravarPerfil() {
        Usuario.apelido = apelido.trim()
        Usuario.corIcone = cores[cor]
        passo = passos.indexOf("pronto")
        Qt.callLater(() => MotorFoco.selecionar(botaoComecar))
    }

    Connections {
        target: Contas
        function onTerminou(operacao, ok, mensagem) {
            if (operacao === "administrador") {
                if (ok) { tela.estadoAdmin = "feito"; campoRoot.texto = ""; Usuario.atualizarAdministrador() }
                else tela.erroAdmin = mensagem
            } else if (operacao === "senha") {
                if (ok) tela.gravarPerfil()
                else tela.erroPerfil = mensagem
            }
        }
    }

    Connections {
        target: Entrada
        enabled: !Teclado.aberto
        function onAcionada(acao) {
            if (acao === Entrada.Voltar) tela.voltar()
            // Passos sem itens para escolher: A avança.
            else if (acao === Entrada.Confirmar && !MotorFoco.atual) tela.avancar()
            else if (acao === Entrada.Mais && tela.atual === "perfil") tela.avancar()
        }
    }

    // Ao trocar de passo, seleciona o primeiro item dele (ou nenhum).
    onPassoChanged: Qt.callLater(() => MotorFoco.selecionarInicial())
    onEstadoAdminChanged: Qt.callLater(() => MotorFoco.selecionarInicial())

    // Cabeçalho
    Item {
        x: 28; width: parent.width - 56; height: 72
        Text {
            x: 16; anchors.verticalCenter: parent.verticalCenter
            text: tela.titulos[tela.atual]
            color: Theme.texto
            font { pixelSize: 22; weight: Font.Medium }
        }
        Row {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            spacing: 10
            Text {
                text: "Passo " + Math.min(tela.passo + 1, tela.totalPassos) + " de " + tela.totalPassos
                color: Theme.textoSecundario
                font.pixelSize: 14
                rightPadding: 6
            }
            Repeater {
                model: tela.totalPassos
                Rectangle {
                    required property int index
                    anchors.verticalCenter: parent.verticalCenter
                    width: 10; height: 10; radius: 5
                    color: index <= Math.min(tela.passo, tela.totalPassos - 1) ? Theme.destaque : Theme.divisoria
                }
            }
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.linha }
    }

    // Conteúdo
    Item {
        id: conteudo
        y: 73; width: parent.width; height: parent.height - 73 - 65

        // Boas-vindas
        Item {
            anchors.fill: parent
            visible: tela.atual === "boasvindas"
            Column {
                x: 80; y: 72; width: 320
                spacing: 16
                Text {
                    text: "Olá, " + Usuario.nomeDoSistema + "."
                    color: Theme.texto
                    font { pixelSize: 60; weight: Font.Bold; letterSpacing: -1 }
                }
                Text {
                    width: 320
                    text: "Bem-vindo ao Lobby. Seu Linux já está configurado, então são só mais alguns passos."
                    color: Theme.textoSuave
                    font.pixelSize: 18
                    lineHeight: 1.3
                    wrapMode: Text.WordWrap
                }
            }
            Column {
                x: 460; y: 56; width: parent.width - 460 - 120
                Text {
                    leftPadding: 16; bottomPadding: 10
                    text: "Encontramos estas configurações no seu sistema"
                    color: Theme.textoSecundario
                    font.pixelSize: 14
                }
                Repeater {
                    model: [
                        { rotulo: "Idioma", valor: EstadoSistema.idioma },
                        { rotulo: "Fuso horário", valor: EstadoSistema.fusoHorario },
                        { rotulo: "Rede", valor: EstadoSistema.nomeRede || "Sem conexão" },
                        { rotulo: "Usuário", valor: Usuario.login }
                    ]
                    Item {
                        required property var modelData
                        width: parent.width; height: 54
                        Text { x: 16; anchors.verticalCenter: parent.verticalCenter; text: parent.modelData.rotulo; color: Theme.texto; font.pixelSize: 18 }
                        Text { anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter } text: parent.modelData.valor; color: Theme.destaque; font.pixelSize: 16 }
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.linhaFraca }
                    }
                }
                Text {
                    leftPadding: 16; topPadding: 16
                    text: "Você pode mudar tudo isso depois em Configurações do sistema."
                    color: Theme.textoSecundario
                    font.pixelSize: 14
                }
            }
        }

        // Administrador
        Item {
            anchors.fill: parent
            visible: tela.atual === "admin"
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 48; width: 600
                height: colunaAdmin.height + 64
                color: Theme.selecionado
                Column {
                    id: colunaAdmin
                    x: 40; y: 32; width: parent.width - 80
                    spacing: 16
                    Row {
                        spacing: 16
                        Image { width: 40; height: 40; sourceSize: Qt.size(80, 80); source: "qrc:/lblaunch/icones/administrador.svg" }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "Tornar " + Usuario.nomeDoSistema + " administrador?"
                            color: Theme.texto
                            font { pixelSize: 24; weight: Font.DemiBold }
                        }
                    }
                    Column {
                        width: parent.width
                        spacing: 8
                        visible: tela.estadoAdmin === "pendente"
                        Text {
                            width: parent.width
                            text: "Seu usuário ainda não é administrador. Sem isso, o Lobby vai pedir a senha do root toda vez que for instalar atualizações e pacotes do sistema."
                            color: Theme.textoSuave; font.pixelSize: 16; lineHeight: 1.25; wrapMode: Text.WordWrap
                            bottomPadding: 12
                        }
                        CampoTexto {
                            id: campoRoot
                            objectName: "campoRoot"
                            width: parent.width
                            rotulo: "Senha do root"
                            placeholder: "Digite a senha do root"
                            pergunta: "Insira a senha do root."
                            senha: true
                            habilitado: tela.atual === "admin" && tela.estadoAdmin === "pendente" && !Contas.ocupado
                            inicial: true
                        }
                        Text {
                            height: 20
                            text: Contas.ocupado ? "Verificando..." : tela.erroAdmin
                            color: Contas.ocupado ? Theme.textoSecundario : Theme.erro
                            font.pixelSize: 14
                        }
                        Row {
                            width: parent.width
                            spacing: 14
                            BotaoDialogo {
                                objectName: "botaoAgoraNao"
                                width: (parent.width - 14) / 2
                                texto: "Agora não"
                                habilitado: tela.atual === "admin" && tela.estadoAdmin === "pendente" && !Contas.ocupado
                                onConfirmado: tela.estadoAdmin = "pulado"
                            }
                            BotaoDialogo {
                                objectName: "botaoTornarAdmin"
                                width: (parent.width - 14) / 2
                                texto: "Tornar administrador"
                                principal: true
                                habilitado: tela.atual === "admin" && tela.estadoAdmin === "pendente" && !Contas.ocupado
                                onConfirmado: tela.tornarAdmin()
                            }
                        }
                    }
                    Column {
                        width: parent.width
                        spacing: 10
                        visible: tela.estadoAdmin === "feito"
                        Text { text: Usuario.nomeDoSistema + " agora é administrador."; color: Theme.destaque; font.pixelSize: 18 }
                        Text {
                            width: parent.width; wrapMode: Text.WordWrap
                            text: "Daqui para frente, atualizações e pacotes pedem a sua própria senha. Vale a partir do próximo login."
                            color: Theme.textoSuave; font.pixelSize: 15
                        }
                    }
                    Text {
                        width: parent.width; wrapMode: Text.WordWrap
                        visible: tela.estadoAdmin === "pulado"
                        text: "Tudo bem. Você pode fazer isso depois em Configurações do sistema, em Usuários."
                        color: Theme.textoSuave; font.pixelSize: 16
                    }
                }
            }
        }

        // Perfil
        Item {
            anchors.fill: parent
            visible: tela.atual === "perfil"
            readonly property bool ativo: visible
            Column {
                x: 120; y: 32; width: 420
                spacing: 12
                Text { text: "Escolha um ícone"; color: Theme.textoSecundario; font.pixelSize: 14 }
                Grid {
                    columns: 4
                    spacing: 14
                    Repeater {
                        model: tela.cores
                        AreaFocavel {
                            id: opcaoCor
                            required property string modelData
                            required property int index
                            objectName: "cor" + index
                            width: (420 - 3 * 14) / 4; height: width
                            habilitado: tela.atual === "perfil" && !Contas.ocupado
                            inicial: index === tela.cor
                            onConfirmado: tela.cor = index
                            Rectangle {
                                anchors.fill: parent
                                radius: width / 2
                                color: opcaoCor.modelData
                                border { color: tela.cor === opcaoCor.index ? Theme.destaque : "transparent"; width: 4 }
                                Rectangle {
                                    visible: tela.cor === opcaoCor.index
                                    anchors { fill: parent; margins: 4 }
                                    radius: width / 2
                                    color: "transparent"
                                    border { color: Theme.fundo; width: 3 }
                                }
                                Text {
                                    anchors.centerIn: parent
                                    text: (tela.apelido.trim().charAt(0) || "A").toUpperCase()
                                    color: "white"
                                    font { pixelSize: 32; weight: Font.Bold }
                                }
                            }
                            // Anel de seleção do cursor (fora do círculo).
                            Rectangle {
                                anchors { fill: parent; margins: -6 }
                                radius: width / 2
                                visible: opcaoCor.selecionado
                                color: "transparent"
                                border { color: Theme.destaque; width: 3 }
                            }
                        }
                    }
                }
            }
            Column {
                x: 120 + 420 + 56; y: 32; width: parent.width - x - 120
                spacing: 14
                CampoTexto {
                    id: campoApelido
                    objectName: "campoApelido"
                    width: parent.width
                    rotulo: "Apelido"
                    pergunta: "Insira um apelido."
                    texto: tela.apelido
                    maximo: 20
                    habilitado: tela.atual === "perfil" && !Contas.ocupado
                    onEditado: tela.apelido = texto
                }
                Text { text: "Já veio do seu usuário do Linux. Mude só se quiser."; color: Theme.textoSecundario; font.pixelSize: 13 }
                AreaFocavel {
                    id: linhaSenha
                    objectName: "linhaSenha"
                    width: parent.width; height: 52
                    habilitado: tela.atual === "perfil" && !Contas.ocupado
                    onConfirmado: tela.trocarSenha = !tela.trocarSenha
                    Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.linhaFraca }
                    Rectangle {
                        anchors.fill: parent
                        color: "transparent"
                        visible: linhaSenha.selecionado
                        border { color: Theme.destaque; width: 3 }
                    }
                    Text { x: 12; anchors.verticalCenter: parent.verticalCenter; text: "Senha"; color: Theme.texto; font.pixelSize: 17 }
                    Text {
                        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                        text: tela.trocarSenha ? "Manter a senha atual" : "Trocar senha"
                        color: Theme.destaque; font.pixelSize: 16
                    }
                }
                CampoTexto {
                    id: senhaAtual
                    objectName: "senhaAtual"
                    visible: tela.trocarSenha
                    width: parent.width
                    rotulo: "Senha atual"; senha: true; tamanhoFonte: 17
                    pergunta: "Insira a senha atual."
                    habilitado: visible && tela.atual === "perfil" && !Contas.ocupado
                }
                Row {
                    visible: tela.trocarSenha
                    width: parent.width
                    spacing: 14
                    CampoTexto {
                        id: senhaNova
                        objectName: "senhaNova"
                        width: (parent.width - 14) / 2
                        rotulo: "Nova senha"; senha: true; tamanhoFonte: 17
                        pergunta: "Insira a nova senha."
                        habilitado: parent.visible && tela.atual === "perfil" && !Contas.ocupado
                    }
                    CampoTexto {
                        id: senhaConfirma
                        objectName: "senhaConfirma"
                        width: (parent.width - 14) / 2
                        rotulo: "Confirmar"; senha: true; tamanhoFonte: 17
                        pergunta: "Confirme a nova senha."
                        habilitado: parent.visible && tela.atual === "perfil" && !Contas.ocupado
                    }
                }
                Text {
                    objectName: "erroPerfil"
                    height: 20
                    text: Contas.ocupado ? "Trocando a senha..." : tela.erroPerfil
                    color: Contas.ocupado ? Theme.textoSecundario : Theme.erro
                    font.pixelSize: 14
                }
            }
        }

        // Tudo pronto
        Column {
            anchors.centerIn: parent
            visible: tela.atual === "pronto"
            spacing: 0
            Avatar {
                anchors.horizontalCenter: parent.horizontalCenter
                tamanho: 140
                cor: tela.cores[tela.cor]
                apelido: tela.apelido
                administrador: false
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 24
                text: "Tudo pronto, " + (tela.apelido.trim() || Usuario.nomeDoSistema) + "!"
                color: Theme.texto
                font { pixelSize: 40; weight: Font.Bold }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 12; bottomPadding: 32
                text: "O Lobby está configurado. Seus jogos e apps vão aparecer na Home."
                color: Theme.textoSuave
                font.pixelSize: 18
            }
            BotaoDialogo {
                id: botaoComecar
                objectName: "botaoComecar"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 240
                texto: "Começar"
                principal: true
                habilitado: tela.atual === "pronto"
                onConfirmado: tela.terminar()
            }
        }
    }

    Rodape {
        dicas: {
            const d = []
            if (tela.passo > 0 && tela.atual !== "pronto") d.push({ botao: "B", texto: "Voltar" })
            if (tela.atual === "perfil") d.push({ botao: "+", texto: "Salvar" })
            else if (tela.atual === "admin" && tela.estadoAdmin === "pendente") d.push({ botao: "A", texto: "OK" })
            else if (tela.atual !== "pronto") d.push({ botao: "A", texto: "OK" })
            return d
        }
    }
}
