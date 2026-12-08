// Novidades (mockup): notícias dos canais seguidos em cartões, 3 por linha,
// "Em destaque" (as 3 mais novas) e "Mais recentes". A abre a notícia; Y ou
// "Procurar canais" abre a lista de canais, onde A segue ou deixa de seguir.
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaNovidades"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal voltar()
    signal abrirEndereco(string endereco)

    // "lista", "canais" ou "noticia".
    property string modo: "lista"
    property var noticia: null
    readonly property var itens: Novidades.itens
    readonly property var destaques: itens.slice(0, 3)
    readonly property var recentes: itens.slice(3)
    // Canais com novidade ainda não vista (selo "Novo" no cabeçalho).
    readonly property var canaisNovos: Novidades.canais.filter(c => c.novo && c.seguindo)
    // Filtro da lista de canais: 0 = todos, 1 = seguidos.
    property int filtroCanais: 0
    property AreaFocavel voltarPara: null
    // Item selecionado, para voltar a ele quando a lista se refaz (feed chegou, seguiu um canal).
    property string chaveAtual: ""
    function reselecionar(item, chave) {
        if (chave === chaveAtual) Qt.callLater(() => { if (item && (MotorFoco.atual === null || !MotorFoco.atual.visible || MotorFoco.atual.chave !== chave)) MotorFoco.selecionar(item) })
    }

    Component.onCompleted: {
        Novidades.atualizar()
        Qt.callLater(() => irParaLista(null))
    }
    Component.onDestruction: Novidades.marcarVisto()

    function irParaLista(alvo) {
        modo = "lista"
        MotorFoco.escopo = conteudo
        MotorFoco.selecionar(alvo ?? cartaoInicial() ?? botaoCanais)
    }
    function cartaoInicial() { return repDestaques.count > 0 ? repDestaques.itemAt(0) : null }
    function abrirNoticia(n, cartao) {
        noticia = n
        voltarPara = cartao
        modo = "noticia"
        MotorFoco.escopo = paginaNoticia
        textoFlick.contentY = 0
    }
    function abrirCanais() {
        voltarPara = MotorFoco.atual
        modo = "canais"
        MotorFoco.escopo = listaCanais
        Qt.callLater(() => { if (repCanais.count > 0) MotorFoco.selecionar(repCanais.itemAt(0)) })
    }

    Connections {
        target: Entrada
        enabled: !AgentePolkit.pedindo
        function onAcionada(acao) {
            if (tela.modo === "noticia") {
                if (acao === Entrada.Voltar) tela.irParaLista(tela.voltarPara)
                else if (acao === Entrada.AcaoX && tela.noticia && tela.noticia.link) tela.abrirEndereco(tela.noticia.link)
                else if (acao === Entrada.Baixo) textoFlick.rolar(80)
                else if (acao === Entrada.Cima) textoFlick.rolar(-80)
            } else if (tela.modo === "canais") {
                if (acao === Entrada.Voltar) tela.irParaLista(tela.voltarPara)
                else if (acao === Entrada.AcaoY) tela.filtroCanais = 1 - tela.filtroCanais
            } else {
                if (acao === Entrada.Voltar) tela.voltar()
                else if (acao === Entrada.AcaoY) tela.abrirCanais()
            }
        }
    }

    // --- Lista ----------------------------------------------------------------
    Item {
        id: lista
        anchors.fill: parent
        visible: tela.modo === "lista"

        Item {
            id: conteudo
            anchors.fill: parent

            Item {
                x: 28; width: parent.width - 56; height: 72
                Icone {
                    id: icone
                    x: 16; anchors.verticalCenter: parent.verticalCenter
                    width: 28; height: 28
                    sourceSize: Qt.size(56, 56)
                    source: "qrc:/lblaunch/icones/novidades.svg"
                }
                Text {
                    anchors { left: icone.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                    text: "Novidades"
                    color: Theme.texto
                    font { pixelSize: 22; weight: Font.Medium }
                }
                Row {
                    anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                    spacing: 12
                    Rectangle {
                        objectName: "seloNovo"
                        visible: tela.canaisNovos.length > 0
                        anchors.verticalCenter: parent.verticalCenter
                        width: linhaNovo.width + 18; height: 44
                        color: Theme.painelClaro
                        Row {
                            id: linhaNovo
                            x: 6; anchors.verticalCenter: parent.verticalCenter
                            spacing: 8
                            Repeater {
                                model: tela.canaisNovos.slice(0, 3)
                                IconeCanal { required property var modelData; canal: modelData; tamanho: 32 }
                            }
                            Text { anchors.verticalCenter: parent.verticalCenter; text: "Novo"; color: Theme.destaque; font.pixelSize: 15 }
                        }
                    }
                    AreaFocavel {
                        id: botaoCanais
                        objectName: "botaoCanais"
                        width: 250; height: 48
                        onConfirmado: tela.abrirCanais()
                        Rectangle {
                            anchors.fill: parent
                            color: botaoCanais.selecionado ? Theme.selecionado : "transparent"
                            border { color: botaoCanais.selecionado ? Theme.destaque : Theme.texto; width: botaoCanais.selecionado ? 3 : 2 }
                        }
                        Text { anchors.centerIn: parent; text: "Procurar canais"; color: Theme.texto; font.pixelSize: 17 }
                        Rectangle {
                            anchors { right: parent.right; top: parent.top; margins: 4 }
                            width: 16; height: 16; radius: 8
                            color: Theme.texto
                            Text { anchors.centerIn: parent; text: "+"; color: Theme.fundo; font { pixelSize: 12; weight: Font.Bold } }
                        }
                    }
                }
                Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
            }

            Flickable {
                id: flick
                x: 80; y: 72; width: parent.width - 160; height: parent.height - 72 - 64
                contentHeight: colunas.height + 24
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Behavior on contentY { NumberAnimation { duration: 120 } }
                function mostrar(item) {
                    const y = item.mapToItem(colunas, 0, 0).y
                    if (y - 40 < contentY) contentY = Math.max(0, y - 40)
                    else if (y + item.height + 12 > contentY + height) contentY = Math.min(contentHeight - height, y + item.height + 12 - height)
                }
                Column {
                    id: colunas
                    y: 14
                    width: parent.width
                    spacing: 10
                    TituloGrupo { visible: tela.destaques.length > 0; texto: "Em destaque"; height: 30 }
                    Grid {
                        columns: 3; spacing: 12
                        Repeater {
                            id: repDestaques
                            model: tela.destaques
                            onItemAdded: (i, item) => tela.reselecionar(item, item.chave)
                            CartaoNoticia { required property var modelData; required property int index; objectName: "noticia" + index; noticia: modelData }
                        }
                    }
                    TituloGrupo { visible: tela.recentes.length > 0; texto: "Mais recentes"; height: 40 }
                    Grid {
                        columns: 3; spacing: 12
                        Repeater {
                            model: tela.recentes
                            onItemAdded: (i, item) => tela.reselecionar(item, item.chave)
                            CartaoNoticia { required property var modelData; required property int index; objectName: "noticia" + (index + 3); noticia: modelData }
                        }
                    }
                    Text {
                        visible: tela.itens.length === 0
                        topPadding: 160
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: Novidades.carregando ? "Carregando..." : "Siga um canal para ver as novidades dele aqui."
                        color: Theme.textoSecundario
                        font.pixelSize: 18
                    }
                }
            }
        }
        Rodape {
            dicas: [{ botao: "Y", texto: "Lista de canais" }, { botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
        }
    }

    // --- Procurar canais ------------------------------------------------------
    Item {
        anchors.fill: parent
        visible: tela.modo === "canais"
        Item {
            x: 28; width: parent.width - 56; height: 72
            Text {
                x: 16; anchors.verticalCenter: parent.verticalCenter
                text: "Procurar canais"
                color: Theme.texto
                font { pixelSize: 22; weight: Font.Medium }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
        }
        Flickable {
            id: flickCanais
            x: 28 + 52; y: 72; width: parent.width - 56 - 52 - 380 - 32; height: parent.height - 72 - 64
            contentHeight: listaCanais.height + 48
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: listaCanais
                y: 24
                width: parent.width
                spacing: 10
                Text { text: "Se você seguir um canal, verá as últimas novidades dele."; color: Theme.textoSuave; font.pixelSize: 17; bottomPadding: 8 }
                Repeater {
                    id: repCanais
                    model: Novidades.canais.filter(c => tela.filtroCanais === 0 || c.seguindo)
                    onItemAdded: (i, item) => tela.reselecionar(item, item.chave)
                    AreaFocavel {
                        id: linhaCanal
                        required property var modelData
                        readonly property string chave: "canal:" + modelData.id
                        objectName: "canal_" + modelData.id
                        width: listaCanais.width; height: 92
                        onConfirmado: Novidades.seguir(modelData.id, !modelData.seguindo)
                        onSelecionadoChanged: if (selecionado) {
                            tela.chaveAtual = chave
                            const y = mapToItem(listaCanais, 0, 0).y
                            if (y < flickCanais.contentY) flickCanais.contentY = Math.max(0, y - 24)
                            else if (y + height > flickCanais.contentY + flickCanais.height) flickCanais.contentY = y + height - flickCanais.height + 24
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: Theme.painelClaro
                            border { color: linhaCanal.selecionado ? Theme.destaque : "transparent"; width: 4 }
                        }
                        IconeCanal { x: 20; anchors.verticalCenter: parent.verticalCenter; canal: linhaCanal.modelData; tamanho: 56 }
                        Column {
                            x: 20 + 56 + 18; anchors.verticalCenter: parent.verticalCenter
                            spacing: 4
                            Text { text: linhaCanal.modelData.nome; color: Theme.texto; font.pixelSize: 20 }
                            Row {
                                spacing: 10
                                Rectangle {
                                    visible: linhaCanal.modelData.novo
                                    width: 56; height: 20
                                    color: Theme.destaque
                                    Text { anchors.centerIn: parent; text: "Novo"; color: Theme.fundo; font.pixelSize: 13 }
                                }
                                Text { text: linhaCanal.modelData.publicador; color: Theme.textoSecundario; font.pixelSize: 14 }
                            }
                        }
                        Text {
                            objectName: "seguindo"
                            visible: linhaCanal.modelData.seguindo
                            anchors { right: parent.right; rightMargin: 20; bottom: parent.bottom; bottomMargin: 14 }
                            text: "Seguindo"
                            color: Theme.textoSuave
                            font.pixelSize: 14
                        }
                    }
                }
            }
        }
        Rectangle {
            x: parent.width - 28 - 380; y: 72; width: 380; height: parent.height - 72 - 64
            color: Theme.menuLateral
            Column {
                x: 32; y: 28; width: parent.width - 64
                spacing: 16
                Text { text: "Mostrar"; color: Theme.textoSecundario; font.pixelSize: 17 }
                Rectangle { width: parent.width; height: 1; color: Theme.linha }
                Repeater {
                    model: ["Todos os canais", "Canais seguidos"]
                    Row {
                        required property string modelData
                        required property int index
                        spacing: 14
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 14; height: 14; radius: 7
                            color: tela.filtroCanais === index ? Theme.destaque : Theme.textoDesativado
                        }
                        Text {
                            text: modelData; color: Theme.texto; font.pixelSize: 17
                            MouseArea { anchors.fill: parent; onClicked: tela.filtroCanais = index }
                        }
                    }
                }
            }
        }
        Rodape {
            dicas: [{ botao: "Y", texto: tela.filtroCanais === 0 ? "Só os seguidos" : "Todos os canais" }, { botao: "B", texto: "Voltar" },
                    { botao: "A", texto: "Seguir" }]
        }
    }

    // --- Notícia --------------------------------------------------------------
    Item {
        id: paginaNoticia
        objectName: "paginaNoticia"
        anchors.fill: parent
        visible: tela.modo === "noticia"
        Item {
            x: 28; width: parent.width - 56; height: 72
            IconeCanal {
                id: iconeNoticia
                x: 16; anchors.verticalCenter: parent.verticalCenter
                canal: tela.noticia ? { cor: tela.noticia.corCanal, tinta: tela.noticia.tintaCanal, inicial: tela.noticia.inicial } : null
                tamanho: 40
            }
            Text {
                anchors { left: iconeNoticia.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                text: tela.noticia ? tela.noticia.nomeCanal : ""
                color: Theme.texto
                font { pixelSize: 20; weight: Font.Medium }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
        }
        Flickable {
            id: textoFlick
            x: 160; y: 72; width: parent.width - 320; height: parent.height - 72 - 64
            contentHeight: corpo.height + 56
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Behavior on contentY { NumberAnimation { duration: 120 } }
            function rolar(d) { contentY = Math.max(0, Math.min(contentHeight - height, contentY + d)) }
            Column {
                id: corpo
                y: 28
                width: parent.width
                spacing: 12
                Rectangle {
                    width: parent.width; height: 300
                    color: tela.noticia ? tela.noticia.cor : "transparent"
                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 80
                        horizontalAlignment: Text.AlignHCenter
                        text: tela.noticia ? tela.noticia.arte : ""
                        color: "white"
                        font { pixelSize: 40; weight: Font.Bold }
                        wrapMode: Text.WordWrap
                    }
                }
                Text {
                    objectName: "tituloNoticia"
                    width: parent.width; topPadding: 12
                    text: tela.noticia ? tela.noticia.titulo : ""
                    color: Theme.texto
                    font { pixelSize: 28; weight: Font.DemiBold }
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
                Text {
                    text: tela.noticia ? tela.noticia.dataTexto : ""
                    color: Theme.textoSecundario
                    font.pixelSize: 14
                }
                Text {
                    width: parent.width; topPadding: 4
                    text: tela.noticia ? tela.noticia.texto : ""
                    color: Theme.textoSuave
                    font.pixelSize: 17
                    lineHeight: 1.5
                    wrapMode: Text.WordWrap
                }
                Text {
                    visible: tela.noticia !== null && tela.noticia.link !== ""
                    width: parent.width; topPadding: 12
                    text: tela.noticia ? "Leia mais em " + tela.noticia.link : ""
                    color: Theme.textoSecundario
                    font.pixelSize: 14
                    elide: Text.ElideRight
                }
            }
        }
        Rodape {
            dicas: tela.noticia && tela.noticia.link ? [{ botao: "X", texto: "Abrir no navegador" }, { botao: "B", texto: "Voltar" }]
                                                     : [{ botao: "B", texto: "Voltar" }]
        }
    }

    // --- Componentes ----------------------------------------------------------
    component IconeCanal: Rectangle {
        property var canal: null
        property int tamanho: 40
        width: tamanho; height: tamanho; radius: tamanho / 2
        color: canal ? canal.cor : "transparent"
        Text {
            anchors.centerIn: parent
            text: parent.canal ? parent.canal.inicial : ""
            color: parent.canal ? parent.canal.tinta : "white"
            font { pixelSize: Math.round(parent.tamanho * 0.42); weight: Font.Bold }
        }
    }

    component CartaoNoticia: AreaFocavel {
        id: cartao
        property var noticia
        readonly property string chave: "noticia:" + noticia.canal + ":" + noticia.titulo
        width: (colunas.width - 24) / 3; height: 186 + 92
        onConfirmado: tela.abrirNoticia(noticia, cartao)
        onSelecionadoChanged: if (selecionado) { tela.chaveAtual = chave; flick.mostrar(cartao) }
        Rectangle { anchors.fill: parent; color: Theme.painelClaro }
        Rectangle {
            width: parent.width; height: 186
            color: cartao.noticia.cor
            Text {
                anchors.centerIn: parent
                width: parent.width - 40
                horizontalAlignment: Text.AlignHCenter
                text: cartao.noticia.arte
                color: "white"
                font { pixelSize: 26; weight: Font.Bold }
                wrapMode: Text.WordWrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
        }
        IconeCanal {
            x: 14; y: 186 + 12
            canal: ({ cor: cartao.noticia.corCanal, tinta: cartao.noticia.tintaCanal, inicial: cartao.noticia.inicial })
            tamanho: 40
        }
        Text {
            x: 14 + 40 + 12; y: 186 + 12
            width: parent.width - x - 14
            text: cartao.noticia.titulo
            color: Theme.texto
            font.pixelSize: 16
            lineHeight: 1.15
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border { color: cartao.selecionado ? Theme.destaque : "transparent"; width: 4 }
        }
    }
}
