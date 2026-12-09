// Configurações do sistema (mockup: tela dividida). Menu com as 16 seções à
// esquerda; as linhas da seção escolhida à direita. No menu, mover já mostra
// a seção; Direita ou A entra nas linhas; Esquerda ou B volta ao menu; B no
// menu volta para a Home. A Página do usuário usa a mesma tela, com outras
// seções (titulo, comAvatar, prefixo).
import QtQuick
import Lobby.Shell

Item {
    id: tela
    objectName: "telaConfiguracoes"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia

    signal voltar()
    signal testarEntrada()

    property string titulo: "Configurações do sistema"
    // Avatar do usuário no cabeçalho, no lugar do ícone de engrenagem.
    property bool comAvatar: false
    // Arquivo de cada seção: prefixo + Id com a primeira letra maiúscula + ".qml".
    property string prefixo: "secoes/Secao"
    property var secoes: [
        { id: "assistencia", nome: "Assistência e segurança" },
        { id: "aviao", nome: "Modo avião" },
        { id: "brilho", nome: "Brilho da tela" },
        { id: "bluetooth", nome: "Áudio Bluetooth" },
        { id: "bloqueio", nome: "Bloqueio da tela" },
        { id: "parental", nome: "Controle parental" },
        { id: "internet", nome: "Internet" },
        { id: "dados", nome: "Gerenciar dados" },
        { id: "usuarios", nome: "Usuários" },
        { id: "avatar", nome: "Avatar" },
        { id: "nfc", nome: "Figuras NFC" },
        { id: "temas", nome: "Temas" },
        { id: "notificacoes", nome: "Notificações" },
        { id: "repouso", nome: "Modo repouso" },
        { id: "controles", nome: "Controles e sensores" },
        { id: "sistema", nome: "Sistema" }
    ]
    // Divisória depois destas seções (mockup).
    property var divisorias: [0, 4, 10, 13]

    property int secao: 0
    // Seção para abrir já de início (id), ex.: "usuarios".
    property string secaoInicial: ""
    readonly property string secaoId: secoes[secao].id
    // true quando a seleção está nas linhas da direita.
    property bool naLista: false

    // Camadas por cima: painel de escolha, diálogo e subtela.
    property var painel: null      // { titulo, nota, opcoes, atual, aoEscolher }
    property var dialogo: null     // { texto, textoOk, aoConfirmar }
    // Subtelas empilhadas (ex.: Internet > Wi-Fi > senha). Os componentes
    // ficam num array; o ListModel só cresce/encolhe no fim, sem recriar
    // as páginas de baixo.
    property var componentesSubtela: []
    ListModel { id: pilha }
    readonly property int totalSubtelas: pilha.count
    readonly property bool camadaAberta: painel !== null || dialogo !== null || pilha.count > 0

    // --- Ações que as seções usam -------------------------------------------
    function escolher(titulo, opcoes, atual, aoEscolher, nota) {
        painel = { titulo: titulo, nota: nota ?? "", opcoes: opcoes, atual: atual, aoEscolher: aoEscolher }
    }
    function confirmar(texto, textoOk, aoConfirmar) {
        dialogo = { texto: texto, textoOk: textoOk, aoConfirmar: aoConfirmar }
    }
    function avisar(texto) { dialogo = { texto: texto, textoOk: "", aoConfirmar: null } }
    function abrirSubtela(titulo, componente) {
        // Reatribui (push num "var" pode mexer numa cópia); o Loader de cada
        // subtela ignora o mesmo componente, então as de baixo não recarregam.
        componentesSubtela = componentesSubtela.concat([componente])
        pilha.append({ titulo: titulo })
    }
    function fecharSubtela() {
        if (pilha.count === 0) return
        pilha.remove(pilha.count - 1)
        componentesSubtela = componentesSubtela.slice(0, -1)
    }

    // --- Foco ----------------------------------------------------------------
    function irParaMenu() {
        naLista = false
        MotorFoco.selecionar(repetidorMenu.itemAt(secao).area)
        MotorFoco.escopo = menu
    }
    function irParaLista() {
        if (!temLinhas()) return
        naLista = true
        MotorFoco.escopo = conteudoSecao
    }
    function temLinhas() {
        const procurar = (item) => {
            for (const filho of item.children) {
                if (filho instanceof AreaFocavel && filho.visible && filho.habilitado) return true
                if (procurar(filho)) return true
            }
            return false
        }
        return carregadorSecao.item !== null && procurar(carregadorSecao.item)
    }
    function dentroDe(item, ancestral) {
        for (let p = item; p; p = p.parent) if (p === ancestral) return true
        return false
    }

    Component.onCompleted: {
        secao = Math.max(0, secoes.findIndex(s => s.id === secaoInicial))
        MotorFoco.escopo = menu
        MotorFoco.selecionar(repetidorMenu.itemAt(secao).area)
    }

    Connections {
        target: MotorFoco
        enabled: !tela.camadaAberta && !Entrada.cartaoAberto
        function onAtualChanged() {
            const a = MotorFoco.atual
            if (!a) return
            // O mouse pode selecionar dos dois lados: o modo acompanha.
            if (tela.dentroDe(a, menu)) {
                if (tela.naLista || MotorFoco.escopo !== menu) { tela.naLista = false; MotorFoco.escopo = menu }
                tela.garantirVisivel(a, menuFlick, menu)
            } else if (tela.dentroDe(a, conteudoSecao)) {
                if (!tela.naLista || MotorFoco.escopo !== conteudoSecao) { tela.naLista = true; MotorFoco.escopo = conteudoSecao }
                tela.garantirVisivel(a, listaFlick, conteudoSecao)
            }
        }
        function onBateuNaBorda(direcao) {
            if (!tela.naLista && direcao === Entrada.Direita) tela.irParaLista()
            else if (tela.naLista && direcao === Entrada.Esquerda) tela.irParaMenu()
        }
    }
    Connections {
        target: Entrada
        enabled: !tela.camadaAberta && !Entrada.cartaoAberto
        function onAcionada(acao) {
            if (acao === Entrada.Voltar) {
                if (tela.naLista) tela.irParaMenu()
                else tela.voltar()
            }
        }
    }

    function garantirVisivel(item, flick, conteudo) {
        const margem = 24
        const y = item.mapToItem(conteudo, 0, 0).y
        const alto = flick.contentHeight - flick.height
        if (y - margem < flick.contentY) flick.contentY = Math.max(0, y - margem)
        else if (y + item.height + margem > flick.contentY + flick.height)
            flick.contentY = Math.min(Math.max(0, alto), y + item.height + margem - flick.height)
    }

    // --- Cabeçalho -----------------------------------------------------------
    Item {
        x: 28; width: parent.width - 56; height: 72
        Icone {
            id: icone
            visible: !tela.comAvatar
            x: 16; anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 30
            sourceSize: Qt.size(60, 60)
            source: "qrc:/lblaunch/icones/configuracoes.svg"
        }
        Avatar {
            visible: tela.comAvatar
            x: 13; anchors.verticalCenter: parent.verticalCenter
            tamanho: 36
        }
        Text {
            objectName: "tituloTela"
            anchors { left: icone.right; leftMargin: tela.comAvatar ? 20 : 14; verticalCenter: parent.verticalCenter }
            text: tela.titulo
            color: Theme.texto
            font { pixelSize: 22; weight: Font.Medium }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.linha }
    }

    // --- Menu ----------------------------------------------------------------
    Rectangle {
        x: 0; y: 72; width: 290; height: parent.height - 72 - 64
        color: Theme.menuLateral
        Flickable {
            id: menuFlick
            anchors.fill: parent
            contentHeight: menu.height + 32
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Behavior on contentY { NumberAnimation { duration: 120 } }
            Column {
                id: menu
                objectName: "menuConfiguracoes"
                x: 36; y: 16
                width: 230
                Repeater {
                    id: repetidorMenu
                    model: tela.secoes
                    Column {
                        id: entrada
                        required property var modelData
                        required property int index
                        readonly property AreaFocavel area: itemMenu
                        width: 230
                        AreaFocavel {
                            id: itemMenu
                            objectName: "secao_" + entrada.modelData.id
                            width: 230; height: 44
                            onSelecionadoChanged: if (selecionado) tela.secao = entrada.index
                            onConfirmado: { tela.secao = entrada.index; tela.irParaLista() }
                            readonly property bool atual: tela.secao === entrada.index
                            Rectangle {
                                anchors.fill: parent
                                color: itemMenu.atual ? Theme.selecionado : "transparent"
                                border { color: itemMenu.selecionado || (itemMenu.atual && tela.naLista) ? Theme.destaque : "transparent"; width: 3 }
                                opacity: itemMenu.selecionado || itemMenu.atual ? 1 : 0
                            }
                            Text {
                                x: 12; anchors.verticalCenter: parent.verticalCenter
                                width: parent.width - 24
                                text: entrada.modelData.nome
                                color: itemMenu.atual ? Theme.destaque : Theme.texto
                                font.pixelSize: 16
                                elide: Text.ElideRight
                            }
                        }
                        Item {
                            width: 230; height: 2
                        }
                        Item {
                            visible: tela.divisorias.indexOf(entrada.index) >= 0
                            width: 230; height: 23
                            Rectangle { x: 6; y: 10; width: 224; height: 1; color: Theme.divisoria }
                        }
                    }
                }
            }
        }
    }

    // --- Conteúdo da seção ---------------------------------------------------
    Flickable {
        id: listaFlick
        x: 290 + 40; y: 72; width: parent.width - x - 56; height: parent.height - 72 - 64
        contentHeight: conteudoSecao.height + 44
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Behavior on contentY { NumberAnimation { duration: 120 } }
        Item {
            id: conteudoSecao
            objectName: "conteudoSecao"
            y: 20
            width: listaFlick.width
            height: carregadorSecao.item ? carregadorSecao.item.height : 0
            Loader {
                id: carregadorSecao
                width: parent.width
                source: tela.prefixo + tela.secaoId.charAt(0).toUpperCase() + tela.secaoId.slice(1) + ".qml"
                onLoaded: { item.width = Qt.binding(() => conteudoSecao.width); item.tela = tela; listaFlick.contentY = 0 }
            }
        }
    }

    Rodape {
        visible: pilha.count === 0
        dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
    }

    // --- Camadas -------------------------------------------------------------
    Repeater {
        model: pilha
        Subtela {
            required property var model
            required property int index
            titulo: model.titulo
            z: 5
            nivel: index
            componente: tela.componentesSubtela[index] ?? null
            configuracoes: tela
            onFechar: tela.fecharSubtela()
        }
    }
    Loader {
        anchors.fill: parent
        active: tela.painel !== null
        z: 6
        sourceComponent: PainelEscolha {
            titulo: tela.painel.titulo
            nota: tela.painel.nota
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
            textoOk: tela.dialogo.textoOk
            onOk: { const f = tela.dialogo.aoConfirmar; tela.dialogo = null; if (f) f() }
            onCancelar: tela.dialogo = null
        }
    }
}
