// Opções do software (+ com um jogo selecionado na Home). Painel grande por
// cima da Home desfocada: cabeçalho com ícone, nome, versão e origem;
// categorias à esquerda e o conteúdo à direita. Só o que faz sentido no
// Linux: pacote e versão, atualização pelo sistema, gamescope por jogo,
// apagar o software (os dados salvos ficam) e onde estão os dados salvos.
import QtQuick
import Lobby.Shell

Item {
    id: opcoes
    objectName: "opcoesJogo"
    anchors.fill: parent

    required property var jogo     // { id, nome, icone, cor }
    signal fechar()
    signal avisar(string texto)

    property var detalhes: ({})
    property bool carregando: true
    property string categoria: "info"
    property string resultadoAtualizar: ""
    property bool confirmandoApagar: false
    property bool apagando: false
    property int revisaoGamescope: 0

    readonly property var categorias: [
        { id: "info", nome: "Informações do software" },
        { id: "atualizar", nome: "Atualizar" },
        { id: "gerenciar", nome: "Gerenciar software" },
        { id: "dados", nome: "Dados salvos" }
    ]
    readonly property var divisorias: [1, 3]
    readonly property bool ehPacote: (detalhes.pacote ?? "") !== ""

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = painel
        Qt.callLater(() => { if (MotorFoco.escopo === painel) MotorFoco.selecionar(menu.itemAt(0).area) })
        Biblioteca.carregarDetalhes(jogo.id)
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    Connections {
        target: Biblioteca
        function onDetalhesProntos(id, d) { if (id === opcoes.jogo.id) { opcoes.detalhes = d; opcoes.carregando = false } }
        function onDesinstalacaoConcluida(id, ok, mensagem) {
            if (id !== opcoes.jogo.id) return
            opcoes.apagando = false
            if (mensagem !== "") opcoes.avisar(mensagem)
            if (ok) opcoes.fechar()
        }
    }
    Connections {
        target: Entrada
        enabled: !Entrada.cartaoAberto && !Teclado.aberto && !opcoes.confirmandoApagar
        function onAcionada(acao) {
            if (acao !== Entrada.Voltar) return
            // Nas linhas da direita, B volta para a categoria; no menu, fecha.
            if (MotorFoco.atual && opcoes.dentroDe(MotorFoco.atual, conteudo)) MotorFoco.selecionar(menu.itemAt(opcoes.indiceCategoria()).area)
            else opcoes.fechar()
        }
    }
    function indiceCategoria() { return categorias.findIndex(c => c.id === categoria) }
    function dentroDe(item, ancestral) {
        for (let p = item; p; p = p.parent) if (p === ancestral) return true
        return false
    }

    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: opcoes.fechar() }

    Rectangle {
        id: painel
        objectName: "painelOpcoesJogo"
        x: 120; width: 1040; height: parent.height
        color: Theme.painel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) opcoes.fechar() } }

        // --- Cabeçalho -------------------------------------------------------
        Rectangle {
            id: iconeJogo
            x: 60; y: 18; width: 100; height: 100
            color: opcoes.jogo.cor ?? Theme.painelClaro
            Image {
                anchors.centerIn: parent
                width: 72; height: 72
                sourceSize: Qt.size(144, 144)
                fillMode: Image.PreserveAspectFit
                source: opcoes.jogo.icone ?? ""
            }
        }
        Column {
            anchors { left: iconeJogo.right; leftMargin: 22; verticalCenter: iconeJogo.verticalCenter }
            spacing: 6
            Text {
                objectName: "nomeOpcoes"
                text: opcoes.jogo.nome
                color: Theme.texto
                font.pixelSize: 28
            }
            Row {
                spacing: 14
                Text {
                    text: opcoes.carregando ? "Lendo informações…"
                                            : (opcoes.detalhes.versao ? "Versão: " + opcoes.detalhes.versao : "Versão desconhecida")
                    color: Theme.textoSuave
                    font.pixelSize: 16
                }
                Rectangle { width: 1; height: 18; color: Theme.linha; visible: !opcoes.carregando }
                Text {
                    visible: !opcoes.carregando
                    text: opcoes.detalhes.origem ?? ""
                    color: Theme.textoSuave
                    font.pixelSize: 16
                }
            }
        }
        Rectangle { x: 30; y: 130; width: parent.width - 60; height: 1; color: Theme.texto; opacity: 0.6 }

        // --- Categorias ------------------------------------------------------
        Rectangle {
            x: 30; y: 131; width: 330; height: parent.height - 131 - 72
            color: Theme.menuLateral
            opacity: 0.6
        }
        Column {
            x: 52; y: 156
            width: 290
            Repeater {
                id: menu
                model: opcoes.categorias
                Column {
                    id: entrada
                    required property var modelData
                    required property int index
                    readonly property AreaFocavel area: item
                    width: 290
                    AreaFocavel {
                        id: item
                        objectName: "categoria_" + entrada.modelData.id
                        width: 290; height: 62
                        readonly property bool atual: opcoes.categoria === entrada.modelData.id
                        onSelecionadoChanged: if (selecionado) { opcoes.categoria = entrada.modelData.id; opcoes.resultadoAtualizar = "" }
                        Rectangle {
                            anchors.fill: parent
                            color: item.atual ? Theme.selecionado : "transparent"
                            border { color: item.selecionado ? Theme.destaque : "transparent"; width: 4 }
                        }
                        // Barra lateral de quem está aberto.
                        Rectangle { x: 12; width: 4; height: parent.height - 20; anchors.verticalCenter: parent.verticalCenter; color: Theme.destaque; visible: item.atual }
                        Text {
                            x: 26; width: parent.width - 36
                            anchors.verticalCenter: parent.verticalCenter
                            text: entrada.modelData.nome
                            color: item.atual ? Theme.destaque : Theme.texto
                            font.pixelSize: 19
                            wrapMode: Text.WordWrap
                        }
                    }
                    Item {
                        visible: opcoes.divisorias.indexOf(entrada.index) >= 0 && entrada.index < opcoes.categorias.length - 1
                        width: 290; height: 25
                        Rectangle { x: 6; y: 12; width: 278; height: 1; color: Theme.divisoria }
                    }
                }
            }
        }

        // --- Conteúdo --------------------------------------------------------
        Item {
            id: conteudo
            objectName: "conteudoOpcoes"
            x: 400; y: 160; width: 560; height: parent.height - y - 80

            Text {
                anchors.centerIn: parent
                visible: opcoes.carregando
                text: "Lendo informações…"
                color: Theme.textoSuave
                font.pixelSize: 17
            }

            // Informações
            Column {
                visible: opcoes.categoria === "info" && !opcoes.carregando
                width: parent.width
                Repeater {
                    model: [
                        ["Origem", opcoes.detalhes.origem ?? ""],
                        ["Pacote", opcoes.detalhes.pacote || "—"],
                        ["Versão", opcoes.detalhes.versao || "—"],
                        ["Comando", opcoes.detalhes.comando ?? ""],
                        ["Atalho", opcoes.detalhes.arquivo ?? ""]
                    ]
                    Item {
                        required property var modelData
                        width: conteudo.width; height: Math.max(62, valorInfo.implicitHeight + 28)
                        Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
                        Text {
                            x: 14; anchors.verticalCenter: parent.verticalCenter
                            text: modelData[0]
                            color: Theme.texto
                            font.pixelSize: 19
                        }
                        Text {
                            id: valorInfo
                            anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter }
                            width: parent.width - 170
                            horizontalAlignment: Text.AlignRight
                            text: modelData[1]
                            color: Theme.textoSuave
                            font.pixelSize: 15
                            wrapMode: Text.WrapAnywhere
                            maximumLineCount: 2
                            elide: Text.ElideMiddle
                        }
                    }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
            }

            // Atualizar
            Column {
                visible: opcoes.categoria === "atualizar" && !opcoes.carregando
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
                ItemOpcao {
                    objectName: "opcao_atualizar"
                    texto: "Procurar atualização"
                    onConfirmado: {
                        const d = opcoes.detalhes
                        if (!opcoes.ehPacote)
                            opcoes.resultadoAtualizar = d.origem === "Steam" ? "As atualizações deste software são feitas pela Steam."
                                                      : d.origem === "Flatpak" ? "As atualizações deste software são feitas pelo Flatpak."
                                                      : "Não foi possível saber de onde este software veio."
                        else if (d.candidata && d.candidata !== d.versao)
                            opcoes.resultadoAtualizar = "Há uma versão nova (" + d.candidata + "). Ela será instalada na próxima atualização do sistema."
                        else
                            opcoes.resultadoAtualizar = "Este software já está na versão mais recente."
                    }
                }
                Descricao {
                    texto: opcoes.resultadoAtualizar !== "" ? opcoes.resultadoAtualizar
                           : "Os jogos instalados pelo sistema são atualizados junto com ele. Aqui você confere se já existe uma versão nova."
                    destaque: opcoes.resultadoAtualizar !== ""
                }
            }

            // Gerenciar
            Column {
                visible: opcoes.categoria === "gerenciar" && !opcoes.carregando
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
                ItemOpcao {
                    objectName: "opcao_gamescope"
                    texto: "Abrir com o gamescope"
                    valor: opcoes.revisaoGamescope >= 0 && Biblioteca.usaGamescope(opcoes.jogo.id) ? "Sim" : "Não"
                    habilitado: Biblioteca.gamescopeInstalado()
                    onConfirmado: {
                        Biblioteca.definirGamescope(opcoes.jogo.id, !Biblioteca.usaGamescope(opcoes.jogo.id))
                        opcoes.revisaoGamescope++
                    }
                }
                Descricao {
                    texto: Biblioteca.gamescopeInstalado()
                           ? "Abre este jogo dentro do gamescope (escala da imagem e limite de quadros). Use só se o jogo tiver problemas de imagem."
                           : "O gamescope não está instalado neste aparelho."
                }
                Item { width: 1; height: 18 }
                Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
                ItemOpcao {
                    objectName: "opcao_apagar"
                    texto: opcoes.apagando ? "Apagando…" : "Apagar o software"
                    habilitado: opcoes.ehPacote && !opcoes.apagando && Execucao.idAtivo !== opcoes.jogo.id
                    onConfirmado: opcoes.confirmandoApagar = true
                }
                Descricao {
                    texto: Execucao.idAtivo === opcoes.jogo.id ? "Feche o software antes de apagá-lo."
                           : opcoes.ehPacote ? "Os dados salvos não serão apagados. Para usar o software de novo, será preciso instalá-lo outra vez. Pede a senha de administrador."
                           : "Este software não veio de um pacote do sistema e não pode ser apagado por aqui."
                }
            }

            // Dados salvos
            Column {
                visible: opcoes.categoria === "dados" && !opcoes.carregando
                width: parent.width
                spacing: 0
                Text {
                    width: parent.width
                    text: "Os dados salvos ficam na pasta pessoal de cada usuário, neste aparelho."
                    color: Theme.texto
                    font.pixelSize: 19
                    wrapMode: Text.WordWrap
                    bottomPadding: 22
                }
                Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
                Item {
                    width: parent.width; height: 84
                    Avatar { x: 12; anchors.verticalCenter: parent.verticalCenter; tamanho: 60 }
                    Column {
                        x: 88; anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 100
                        spacing: 4
                        Text { text: Usuario.apelido; color: Theme.texto; font.pixelSize: 20 }
                        Row {
                            spacing: 6
                            Rectangle {
                                width: 18; height: 18; radius: 9
                                anchors.verticalCenter: parent.verticalCenter
                                color: (opcoes.detalhes.pastaDados ?? "") !== "" ? Theme.destaque : Theme.textoDesativado
                                Text { anchors.centerIn: parent; text: (opcoes.detalhes.pastaDados ?? "") !== "" ? "✓" : "–"; color: Theme.painel; font { pixelSize: 13; weight: Font.Bold } }
                            }
                            Text {
                                objectName: "estadoDados"
                                text: (opcoes.detalhes.pastaDados ?? "") !== "" ? "Há dados salvos neste aparelho" : "Nenhum dado salvo encontrado"
                                color: Theme.textoSuave
                                font.pixelSize: 16
                            }
                        }
                        Text {
                            visible: (opcoes.detalhes.pastaDados ?? "") !== ""
                            width: parent.width
                            text: opcoes.detalhes.pastaDados ?? ""
                            color: Theme.textoSecundario
                            font.pixelSize: 13
                            elide: Text.ElideMiddle
                        }
                    }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.linhaFraca }
            }
        }

        Rodape {
            dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
        }
    }

    Loader {
        anchors.fill: parent
        active: opcoes.confirmandoApagar
        sourceComponent: DialogoConfirmacao {
            texto: "Apagar " + opcoes.jogo.nome + "?"
            subtitulo: "Os dados salvos serão mantidos."
            imagem: opcoes.jogo.icone ?? ""
            corImagem: opcoes.jogo.cor ?? Theme.painelClaro
            textoOk: "Apagar"
            onOk: { opcoes.confirmandoApagar = false; opcoes.apagando = true; Biblioteca.desinstalar(opcoes.jogo.id, opcoes.detalhes.pacote) }
            onCancelar: opcoes.confirmandoApagar = false
        }
    }

    // Linha que recebe seleção, com valor opcional à direita.
    component ItemOpcao: AreaFocavel {
        id: linha
        property string texto: ""
        property string valor: ""
        width: conteudo.width; height: 64
        opacity: habilitado ? 1 : 0.45
        Rectangle {
            anchors.fill: parent
            color: linha.selecionado ? Theme.selecionado : "transparent"
            border { color: linha.selecionado ? Theme.destaque : "transparent"; width: 4 }
        }
        Text { x: 16; anchors.verticalCenter: parent.verticalCenter; text: linha.texto; color: Theme.texto; font.pixelSize: 21 }
        Text {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            text: linha.valor; color: Theme.destaque; font.pixelSize: 18
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.linhaFraca; visible: !linha.selecionado }
    }
    component Descricao: Text {
        property string texto: ""
        property bool destaque: false
        width: conteudo.width
        leftPadding: 18; rightPadding: 18; topPadding: 14; bottomPadding: 14
        text: texto
        color: destaque ? Theme.texto : Theme.textoSuave
        font.pixelSize: 16
        lineHeight: 1.2
        wrapMode: Text.WordWrap
    }
}
