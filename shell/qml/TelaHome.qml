// Home: usuário e status no topo, fileira fixa de 12 tiles com rolagem
// estilo Netflix, 9 atalhos redondos e o rodapé.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaHome"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal abrirAtalho(string id, string nome)
    signal abrirUsuario()
    signal iniciarJogo(int indice)
    signal abrirOpcoes(int indice)
    signal fecharJogo()

    // Jogos e apps instalados ({id, nome, icone, cor}), o último usado primeiro.
    // O jogo aberto, por ter sido o último usado, fica no primeiro tile.
    property var jogos: Biblioteca.jogos
    readonly property string idRodando: Execucao.idAtivo

    readonly property var atalhos: [
        { id: "navegador", nome: "Navegador" },
        { id: "novidades", nome: "Novidades" },
        { id: "loja", nome: "Loja" },
        { id: "galeria", nome: "Galeria" },
        { id: "cartuchos", nome: "Cartuchos digitais" },
        { id: "controles", nome: "Controles" },
        { id: "compartilhado", nome: "Jogo compartilhado" },
        { id: "configuracoes", nome: "Configurações do sistema" },
        { id: "energia", nome: "Energia" }
    ]

    // Medidas da fileira (iguais ao mockup).
    // 12 espaços no mínimo; com mais jogos, a fileira cresce um por jogo.
    readonly property int espacosMinimos: 12
    readonly property int totalTiles: Math.max(espacosMinimos, jogos.length)
    readonly property int ladoTile: 270
    readonly property int espacoTile: 14
    readonly property int margemFileira: 60
    readonly property int passo: ladoTile + espacoTile
    readonly property int tilesInteiros: 4

    property AreaFocavel ultimoTile: null
    // Item para selecionar ao abrir (objectName), para voltar de outra tela
    // exatamente de onde saiu. Vazio = primeiro jogo.
    property string selecaoInicial: ""
    // Último item da Home selecionado (o Main guarda para a próxima vez).
    signal selecaoMudou(string nome)
    property bool animarRolagem: false
    property bool ativa: true

    readonly property AreaFocavel atual: MotorFoco.atual
    readonly property bool tileSelecionado: atual !== null && atual.objectName.startsWith("tile")
    readonly property bool atalhoSelecionado: atual !== null && atual.objectName.startsWith("atalho")

    Component.onCompleted: {
        MotorFoco.escopo = tela
        const alvo = encontrar(selecaoInicial)
        // O último jogo também volta, para "subir" dos atalhos cair nele.
        const jogo = encontrar(selecaoTile)
        if (jogo) MotorFoco.selecionar(jogo)
        animarRolagem = true
        MotorFoco.selecionar(alvo ?? jogo ?? fileira.itemAt(0) ?? null)
    }

    // Último tile selecionado, para restaurar junto com a seleção.
    property string selecaoTile: ""

    function encontrar(nome) {
        if (!nome) return null
        if (nome === botaoUsuario.objectName) return botaoUsuario
        for (let i = 0; i < fileira.count; ++i)
            if (fileira.itemAt(i).objectName === nome) return fileira.itemAt(i)
        for (let i = 0; i < repetidorAtalhos.count; ++i)
            if (repetidorAtalhos.itemAt(i).objectName === nome) return repetidorAtalhos.itemAt(i)
        return null
    }

    onAtualChanged: {
        const n = atual ? atual.objectName : ""
        if (!animarRolagem) return // ainda abrindo: não sobrescreve o que o Main guardou
        if (n === "usuario" || n.startsWith("tile") || n.startsWith("atalho_")) selecaoMudou(n)
    }

    // Rola o mínimo para o tile caber entre a margem esquerda e o 4º espaço.
    function garantirVisivel(tile) {
        const limiteDireito = margemFileira + tilesInteiros * ladoTile + (tilesInteiros - 1) * espacoTile
        let x = flick.contentX
        if (tile.x - x < margemFileira) x = tile.x - margemFileira
        else if (tile.x + ladoTile - x > limiteDireito) x = tile.x + ladoTile - limiteDireito
        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, x))
    }

    function rolar(direcao) {
        flick.contentX = Math.max(0, Math.min(flick.contentWidth - flick.width, flick.contentX + direcao * passo))
    }

    Connections {
        target: Entrada
        enabled: tela.ativa
        function onAcionada(acao) {
            if (acao === Entrada.Mais && tela.tileSelecionado && tela.atual.temJogo) tela.abrirOpcoes(tela.atual.indice)
            else if (acao === Entrada.AcaoX && tela.tileSelecionado && tela.atual.rodando) tela.fecharJogo()
        }
    }

    // Topo
    AreaFocavel {
        id: botaoUsuario
        objectName: "usuario"
        x: 48; y: (88 - height) / 2
        width: 54; height: 54
        baixo: tela.ultimoTile
        onConfirmado: tela.abrirUsuario()
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border { color: botaoUsuario.selecionado ? Theme.destaque : Theme.linhaFraca; width: 3 }
        }
        Avatar { anchors.centerIn: parent; tamanho: 48 }
    }
    BarraStatus {
        anchors { right: parent.right; rightMargin: 48 }
        y: (88 - height) / 2
    }

    // Nome do jogo selecionado
    Text {
        objectName: "nomeJogo"
        x: 64; y: 96
        height: 32
        verticalAlignment: Text.AlignVCenter
        text: tela.tileSelecionado && tela.atual.temJogo ? (tela.jogos[tela.atual.indice]?.nome ?? "") : ""
        color: Theme.destaque
        font { pixelSize: 20; weight: Font.Medium }
    }

    // Fileira de tiles
    Flickable {
        id: flick
        objectName: "fileira"
        y: 134
        width: parent.width
        height: tela.ladoTile
        contentWidth: tela.margemFileira * 2 + tela.totalTiles * tela.ladoTile + (tela.totalTiles - 1) * tela.espacoTile
        contentHeight: height
        // Arrastar com o dedo (ou com o mouse) rola a fileira; o toque num
        // tile continua sendo um clique.
        interactive: true
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        Behavior on contentX { enabled: tela.animarRolagem; NumberAnimation { duration: 250; easing.type: Easing.OutCubic } }

        WheelHandler {
            onWheel: (evento) => tela.rolar(evento.angleDelta.y > 0 || evento.angleDelta.x > 0 ? -1 : 1)
        }

        Repeater {
            id: fileira
            model: tela.totalTiles
            AreaFocavel {
                id: tile
                required property int index
                readonly property int indice: index
                readonly property bool temJogo: index < tela.jogos.length
                readonly property var jogo: temJogo ? tela.jogos[index] : null
                readonly property bool rodando: jogo !== null && jogo.id !== undefined && jogo.id === tela.idRodando
                objectName: "tile" + index
                inicial: index === 0
                x: tela.margemFileira + index * tela.passo
                width: tela.ladoTile; height: tela.ladoTile
                onSelecionadoChanged: if (selecionado) { tela.ultimoTile = tile; tela.garantirVisivel(tile) }
                onConfirmado: if (temJogo) tela.iniciarJogo(index)

                // Espaço vazio: selecionável, mas sem jogo.
                Rectangle {
                    anchors.fill: parent
                    visible: !tile.temJogo
                    color: Theme.claro ? "#DCDCE0" : "#323237"
                    border { color: Theme.claro ? "#C8C8CE" : "#3C3C42"; width: 1 }
                }
                Rectangle {
                    anchors.fill: parent
                    visible: tile.temJogo
                    color: tile.jogo?.cor ?? "transparent"
                    // Ícone do jogo no centro; sem ícone, o nome.
                    Image {
                        id: iconeJogo
                        anchors.centerIn: parent
                        width: 150; height: 150
                        sourceSize: Qt.size(256, 256)
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                        asynchronous: true
                        source: tile.jogo?.icone ?? ""
                        visible: status === Image.Ready
                    }
                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 32
                        visible: !iconeJogo.visible
                        text: tile.jogo?.nome ?? ""
                        color: "white"
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.Wrap
                        font { pixelSize: 26; weight: Font.Bold }
                    }
                }
                // Jogo em uso: avatar de quem está usando e o selo "Em uso".
                Row {
                    objectName: "marcaRodando"
                    visible: tile.rodando
                    anchors { left: parent.left; bottom: parent.bottom; margins: 14 }
                    spacing: 8
                    Avatar {
                        tamanho: 42
                        border { color: "white"; width: 2 }
                    }
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: textoEmUso.implicitWidth + 28; height: 34; radius: 17
                        color: Qt.rgba(0, 0, 0, 0.6)
                        Text {
                            id: textoEmUso
                            anchors.centerIn: parent
                            text: "Em uso"
                            color: "white"
                            font { pixelSize: 16; weight: Font.Medium }
                        }
                    }
                }
                // Seleção: borda de destaque com um contorno escuro por dentro.
                Rectangle {
                    anchors.fill: parent
                    visible: tile.selecionado
                    color: "transparent"
                    border { color: Theme.destaque; width: 4 }
                    Rectangle {
                        anchors { fill: parent; margins: 4 }
                        color: "transparent"
                        border { color: Theme.fundo; width: 3 }
                    }
                }
            }
        }
    }

    // Atalhos
    Row {
        id: linhaAtalhos
        anchors.horizontalCenter: parent.horizontalCenter
        y: 448
        spacing: 18
        Repeater {
            id: repetidorAtalhos
            model: tela.atalhos
            AreaFocavel {
                id: atalho
                required property var modelData
                required property int index
                objectName: "atalho_" + modelData.id
                width: 60; height: 60
                cima: tela.ultimoTile
                onConfirmado: tela.abrirAtalho(modelData.id, modelData.nome)

                // Anel externo de seleção (com uma folga da cor do fundo).
                Rectangle {
                    anchors { fill: parent; margins: -6 }
                    radius: width / 2
                    visible: atalho.selecionado
                    color: "transparent"
                    border { color: Theme.destaque; width: 3 }
                }
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: Theme.painelClaro
                    border { color: atalho.selecionado ? Theme.destaque : Theme.painelClaro; width: 3 }
                    Icone {
                        anchors.centerIn: parent
                        width: 28; height: 28
                        sourceSize: Qt.size(56, 56)
                        source: "qrc:/lblaunch/icones/" + atalho.modelData.id + ".svg"
                    }
                }
            }
        }
    }
    Text {
        objectName: "nomeAtalho"
        anchors.horizontalCenter: parent.horizontalCenter
        y: 522
        height: 24
        text: tela.atalhoSelecionado ? tela.atual.modelData.nome : ""
        color: Theme.destaque
        font.pixelSize: 17
    }

    Rodape {
        // Com um diálogo por cima (ex.: fechar o jogo), as dicas seguem o tile de baixo.
        readonly property AreaFocavel tileDasDicas: tela.tileSelecionado ? tela.atual : (!tela.ativa ? tela.ultimoTile : null)
        dicas: tileDasDicas && tileDasDicas.rodando
               ? [{ botao: "+", texto: "Opções" }, { botao: "X", texto: "Fechar software" }, { botao: "A", texto: "Continuar" }]
               : [{ botao: "+", texto: "Opções" }, { botao: "A", texto: "Iniciar" }]
    }
}
