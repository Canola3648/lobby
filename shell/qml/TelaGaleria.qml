// Galeria (mockup): capturas de tela e vídeos das pastas Imagens e Vídeos,
// em grade de 4 por linha (16:9), do mais novo para o mais antigo. A abre o
// visualizador em tela cheia; Y filtra; X entra na seleção múltipla para
// apagar várias de uma vez. Apagar manda para a lixeira.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaGaleria"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal voltar()

    // Filtro: "" = tudo, "capturas", "videos" ou a origem (id do jogo).
    property string filtro: ""
    readonly property var itens: Galeria.itens.filter(i =>
        filtro === "" || (filtro === "capturas" && !i.video) || (filtro === "videos" && i.video) || i.origem === filtro)
    // Visualizador aberto (índice em "itens") ou -1.
    property int vendo: -1
    property bool selecionando: false
    property var marcados: []          // caminhos
    property string selecaoAtual: ""   // caminho do item selecionado, para voltar a ele
    property var painel: null          // { titulo, opcoes, atual, aoEscolher }
    property var dialogo: null         // { texto, subtitulo, textoOk, aoConfirmar }
    readonly property bool camadaAberta: painel !== null || dialogo !== null

    function marcar(caminho) {
        const i = marcados.indexOf(caminho)
        marcados = i >= 0 ? marcados.filter(c => c !== caminho) : marcados.concat([caminho])
    }
    function selecionarItem(indice) {
        const item = grade.itemAt(Math.max(0, Math.min(indice, itens.length - 1)))
        if (item) MotorFoco.selecionar(item)
    }
    function indiceDe(caminho) { return itens.findIndex(i => i.caminho === caminho) }

    Component.onCompleted: {
        MotorFoco.escopo = grade.count > 0 ? conteudo : tela
        selecionarItem(0)
    }
    // A lista mudou (captura nova, filtro, apagou): mantém a seleção onde dá.
    // No visualizador, continua no mesmo arquivo (uma captura nova entra no começo da lista).
    property string caminhoVendo: ""
    onVendoChanged: caminhoVendo = vendo >= 0 && vendo < itens.length ? itens[vendo].caminho : ""
    onItensChanged: {
        // Na hora, sem esperar: senão o visualizador mostra por um instante
        // outro item e o player do vídeo recomeça.
        if (vendo >= 0) {
            const v = indiceDe(caminhoVendo)
            vendo = v >= 0 ? v : Math.min(vendo, itens.length - 1)
        }
        Qt.callLater(atualizarSelecao)
    }
    function atualizarSelecao() {
        const i = indiceDe(selecaoAtual)
        selecionarItem(i >= 0 ? i : 0)
    }

    Connections {
        target: Entrada
        enabled: !tela.camadaAberta && !Entrada.cartaoAberto
        function onAcionada(acao) {
            if (tela.vendo >= 0) {
                const video = player.funcionando ? player.item : null
                if (acao === Entrada.Voltar) { const i = tela.vendo; tela.vendo = -1; tela.selecionarItem(i) }
                else if (video && acao === Entrada.Confirmar) video.alternar()
                else if (video && acao === Entrada.Esquerda) video.pular(-5000)
                else if (video && acao === Entrada.Direita) video.pular(5000)
                else if (acao === Entrada.Esquerda || acao === Entrada.L) tela.vendo = (tela.vendo - 1 + tela.itens.length) % tela.itens.length
                else if (acao === Entrada.Direita || acao === Entrada.R) tela.vendo = (tela.vendo + 1) % tela.itens.length
                else if (acao === Entrada.AcaoY) tela.mostrarDetalhes(tela.itens[tela.vendo])
                else if (acao === Entrada.AcaoX) tela.confirmarApagar([tela.itens[tela.vendo].caminho])
                return
            }
            if (acao === Entrada.Voltar) {
                if (tela.selecionando) { tela.selecionando = false; tela.marcados = [] }
                else tela.voltar()
            } else if (acao === Entrada.AcaoY && !tela.selecionando) {
                tela.escolherFiltro()
            } else if (acao === Entrada.AcaoX && tela.itens.length > 0) {
                if (!tela.selecionando) { tela.selecionando = true; tela.marcados = [] }
                else if (tela.marcados.length > 0) tela.confirmarApagar(tela.marcados)
            }
        }
    }
    // O visualizador cobre tudo: as setas trocam de foto, não de item da grade.
    Binding { target: MotorFoco; property: "escopo"; value: tela; when: tela.vendo >= 0 && !tela.camadaAberta }

    function escolherFiltro() {
        const origens = []
        for (const i of Galeria.itens) if (!origens.some(o => o.id === i.origem)) origens.push({ id: i.origem, nome: i.nome })
        const ids = ["", "capturas", "videos"].concat(origens.map(o => o.id))
        const nomes = ["Todas", "Só capturas de tela", "Só vídeos"].concat(origens.map(o => o.nome))
        painel = { titulo: "Filtrar", opcoes: nomes, atual: Math.max(0, ids.indexOf(filtro)),
                   aoEscolher: (i) => { filtro = ids[i]; selecaoAtual = "" } }
    }
    function mostrarDetalhes(item) {
        const d = Galeria.detalhes(item.caminho)
        dialogo = { texto: item.nome + " · " + item.data,
                    subtitulo: (d.resolucao ? d.resolucao + " · " : "") + d.tamanho + "\n" + d.pasta + "/" + d.arquivo,
                    textoOk: "", aoConfirmar: null }
    }
    function confirmarApagar(caminhos) {
        const n = caminhos.length
        const video = n === 1 && Galeria.ehVideo(caminhos[0])
        dialogo = { texto: video ? "Apagar este vídeo?" : n === 1 ? "Apagar esta captura?" : "Apagar " + n + " capturas?",
                    subtitulo: "Os arquivos vão para a lixeira.", textoOk: "Apagar",
                    aoConfirmar: () => {
                        Galeria.apagar(caminhos)
                        selecionando = false
                        marcados = []
                        if (vendo >= 0 && itens.length === 0) vendo = -1
                    } }
    }

    // --- Cabeçalho -----------------------------------------------------------
    Item {
        x: 28; width: parent.width - 56; height: 72
        Icone {
            id: icone
            x: 16; anchors.verticalCenter: parent.verticalCenter
            width: 28; height: 28
            sourceSize: Qt.size(56, 56)
            source: "qrc:/lblaunch/icones/galeria.svg"
        }
        Text {
            anchors { left: icone.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
            text: "Galeria"
            color: Theme.texto
            font { pixelSize: 22; weight: Font.Medium }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
    }
    Item {
        x: 80; y: 72; width: parent.width - 160; height: 44
        Text {
            objectName: "contagemGaleria"
            anchors.verticalCenter: parent.verticalCenter
            text: tela.selecionando ? "Escolha as capturas (" + tela.marcados.length + " marcada" + (tela.marcados.length === 1 ? "" : "s") + ")"
                  : (tela.filtro === "" ? "Todas as capturas de tela e vídeos" : tela.filtro === "capturas" ? "Capturas de tela"
                     : tela.filtro === "videos" ? "Vídeos" : (tela.itens[0]?.nome ?? "")) + " (" + tela.itens.length + ")"
            color: Theme.textoSuave
            font.pixelSize: 15
        }
        Text {
            anchors { right: parent.right; verticalCenter: parent.verticalCenter }
            text: "Imagens e Vídeos deste aparelho"
            color: Theme.textoSecundario
            font.pixelSize: 15
        }
    }

    // --- Grade ---------------------------------------------------------------
    Flickable {
        id: flick
        x: 80; y: 120; width: parent.width - 160; height: parent.height - y - 64
        contentHeight: conteudo.height + 24
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Behavior on contentY { NumberAnimation { duration: 120 } }
        Grid {
            id: conteudo
            y: 4
            columns: 4
            spacing: 14
            readonly property real lado: (flick.width - 3 * spacing) / 4
            Repeater {
                id: grade
                model: tela.itens
                AreaFocavel {
                    id: item
                    required property var modelData
                    required property int index
                    objectName: "foto" + index
                    width: conteudo.lado; height: Math.round(conteudo.lado * 9 / 16)
                    readonly property bool marcado: tela.marcados.indexOf(modelData.caminho) >= 0
                    onSelecionadoChanged: if (selecionado) {
                        tela.selecaoAtual = modelData.caminho
                        const y = item.y + conteudo.y
                        if (y < flick.contentY) flick.contentY = Math.max(0, y - 8)
                        else if (y + height > flick.contentY + flick.height) flick.contentY = y + height - flick.height + 8
                    }
                    onConfirmado: {
                        if (tela.selecionando) tela.marcar(modelData.caminho)
                        else tela.vendo = index
                    }
                    Rectangle { anchors.fill: parent; color: Theme.painelClaro }
                    Image {
                        anchors.fill: parent
                        visible: source != ""
                        source: item.modelData.video ? item.modelData.miniatura : item.modelData.url
                        sourceSize: Qt.size(320, 180)
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        cache: false
                    }
                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop { position: 0; color: Qt.rgba(0, 0, 0, 0.45) }
                            GradientStop { position: 0.35; color: "transparent" }
                        }
                    }
                    Text {
                        x: 10; y: 8
                        width: parent.width - 20
                        text: item.modelData.nome
                        color: "white"
                        font.pixelSize: 13
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        visible: item.modelData.video
                        anchors { right: parent.right; bottom: parent.bottom; margins: 8 }
                        width: 30; height: 22
                        color: Qt.rgba(0, 0, 0, 0.6)
                        Text { anchors.centerIn: parent; text: "▶"; color: "white"; font.pixelSize: 12 }
                    }
                    // Seleção múltipla: marcador redondo no canto.
                    Rectangle {
                        visible: tela.selecionando
                        anchors { right: parent.right; top: parent.top; margins: 8 }
                        width: 26; height: 26; radius: 13
                        color: item.marcado ? Theme.destaque : Qt.rgba(0, 0, 0, 0.5)
                        border { color: "white"; width: 2 }
                        Text { anchors.centerIn: parent; visible: item.marcado; text: "✓"; color: "white"; font { pixelSize: 15; weight: Font.Bold } }
                    }
                    Rectangle {
                        anchors.fill: parent
                        visible: item.selecionado
                        color: "transparent"
                        border { color: Theme.destaque; width: 4 }
                        Rectangle { anchors { fill: parent; margins: 4 } color: "transparent"; border { color: Theme.fundo; width: 2 } }
                    }
                }
            }
        }
    }
    Text {
        anchors.centerIn: parent
        visible: tela.itens.length === 0
        horizontalAlignment: Text.AlignHCenter
        text: Galeria.itens.length === 0
              ? "Nenhuma captura ainda.\nUse o botão de captura do controle, View + LB ou Print Screen."
              : "Nada com este filtro."
        color: Theme.textoSecundario
        font.pixelSize: 18
        lineHeight: 1.3
    }

    Rodape {
        visible: tela.vendo < 0
        dicas: tela.selecionando
               ? [{ botao: "X", texto: "Apagar" }, { botao: "B", texto: "Cancelar" }, { botao: "A", texto: "Marcar" }]
               : tela.itens.length > 0
                 ? [{ botao: "Y", texto: "Filtrar" }, { botao: "X", texto: "Seleção múltipla" }, { botao: "B", texto: "Voltar" }, { botao: "A", texto: "Abrir" }]
                 : [{ botao: "Y", texto: "Filtrar" }, { botao: "B", texto: "Voltar" }]
    }

    // --- Visualizador --------------------------------------------------------
    Rectangle {
        id: visualizador
        objectName: "visualizador"
        anchors.fill: parent
        visible: tela.vendo >= 0
        color: "black"
        // Pelo caminho, não pelo índice: a lista pode mudar com o visualizador aberto.
        readonly property var item: tela.vendo >= 0 ? (tela.itens.find(i => i.caminho === tela.caminhoVendo) ?? null) : null
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) { const i = tela.vendo; tela.vendo = -1; tela.selecionarItem(i) } } }
        Image {
            anchors.fill: parent
            visible: visualizador.item && !visualizador.item.video
            source: visualizador.item && !visualizador.item.video ? visualizador.item.url : ""
            sourceSize: Qt.size(1920, 1080)
            fillMode: Image.PreserveAspectFit
            asynchronous: true
            cache: false
        }
        // Vídeo: player num arquivo à parte (ver PlayerVideo.qml).
        Loader {
            id: player
            objectName: "carregadorPlayer"
            anchors.fill: parent
            active: visualizador.visible && (visualizador.item?.video ?? false)
            source: "PlayerVideo.qml"
            onLoaded: { item.ativo = Qt.binding(() => tela.visible); item.source = Qt.binding(() => visualizador.item?.url ?? ""); item.capa = Qt.binding(() => visualizador.item?.miniatura ?? "") }
            readonly property bool funcionando: status === Loader.Ready
        }
        Text {
            anchors.centerIn: parent
            visible: player.active && player.status === Loader.Error
            text: "Não é possível tocar vídeos: falta o módulo de mídia do Qt."
            color: "#D7D7DD"
            font.pixelSize: 20
        }
        Rectangle {
            width: parent.width; height: 64
            color: Qt.rgba(0, 0, 0, 0.75)
            Text { x: 32; anchors.verticalCenter: parent.verticalCenter; text: visualizador.item?.nome ?? ""; color: "white"; font.pixelSize: 18 }
            Text { anchors.right: parent.right; anchors.rightMargin: 32; anchors.verticalCenter: parent.verticalCenter; text: visualizador.item?.data ?? ""; color: "#D7D7DD"; font.pixelSize: 15 }
        }
        Repeater {
            model: [-1, 1]
            Rectangle {
                required property int modelData
                visible: tela.itens.length > 1
                x: modelData < 0 ? 20 : parent.width - width - 20
                y: 316; width: 48; height: 88
                color: Qt.rgba(0, 0, 0, 0.5)
                Text { anchors.centerIn: parent; text: modelData < 0 ? "‹" : "›"; color: "white"; font.pixelSize: 44 }
                MouseArea {
                    anchors.fill: parent
                    onClicked: tela.vendo = (tela.vendo + modelData + tela.itens.length) % tela.itens.length
                }
            }
        }
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width; height: 64
            color: Qt.rgba(0, 0, 0, 0.75)
            Text {
                objectName: "posicaoVisualizador"
                x: 32; anchors.verticalCenter: parent.verticalCenter
                text: (tela.vendo + 1) + " / " + tela.itens.length
                color: "#D7D7DD"
                font.pixelSize: 15
            }
            Row {
                anchors { right: parent.right; rightMargin: 32; verticalCenter: parent.verticalCenter }
                spacing: 24
                Repeater {
                    model: (player.funcionando ? [{ botao: "A", texto: player.item?.tocando ? "Pausar" : "Tocar" }] : [])
                           .concat([{ botao: "Y", texto: "Detalhes" }, { botao: "X", texto: "Apagar" }, { botao: "B", texto: "Voltar" }])
                    Row {
                        required property var modelData
                        spacing: 8
                        Glifo { anchors.verticalCenter: parent.verticalCenter; botao: modelData.botao; corTexto: "black" }
                        Text { anchors.verticalCenter: parent.verticalCenter; text: modelData.texto; color: "white"; font.pixelSize: 16 }
                    }
                }
            }
        }
    }

    // --- Camadas -------------------------------------------------------------
    Loader {
        anchors.fill: parent
        active: tela.painel !== null
        z: 6
        sourceComponent: PainelEscolha {
            titulo: tela.painel.titulo
            opcoes: tela.painel.opcoes
            atual: tela.painel.atual
            onEscolher: (i) => { const f = tela.painel.aoEscolher; tela.painel = null; f(i) }
            onFechar: tela.painel = null
        }
    }
    Loader {
        anchors.fill: parent
        active: tela.dialogo !== null
        z: 7
        sourceComponent: DialogoConfirmacao {
            texto: tela.dialogo.texto
            subtitulo: tela.dialogo.subtitulo ?? ""
            textoOk: tela.dialogo.textoOk
            onOk: { const f = tela.dialogo.aoConfirmar; tela.dialogo = null; if (f) f() }
            onCancelar: tela.dialogo = null
        }
    }
}
