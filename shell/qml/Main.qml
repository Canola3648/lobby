// Janela principal do shell. O conteúdo é desenhado em 1280×720 (resolução
// do mockup) e escalado para a tela, mantendo a proporção.
import QtQuick
import QtQuick.Window

Window {
    id: janela
    objectName: "janelaPrincipal"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia
    visible: true
    title: "Aspis"
    color: Theme.fundo

    // Tela atual: primeiroBoot, bloqueio, repouso, home, configuracoes, jogo, provisoria ou teste. "--tela=home" pula o bloqueio.
    // Decidida uma vez só, na abertura: não pode ser binding, senão marcar o
    // primeiro boot como concluído trocaria a tela para o bloqueio no meio do
    // "Começar", em vez de ir para a Home.
    property string tela: ""
    function telaInicial() {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--tela=")) return arg.slice(7)
        return Usuario.primeiroBootConcluido ? "bloqueio" : "primeiroBoot"
    }
    Component.onCompleted: {
        if (tela === "") tela = telaInicial()
        // O BlueZ religa o adaptador no boot; o modo avião manda.
        if (Configuracoes.valor("aviao")) Bluetooth.ligar(false)
        // Compositor dos jogos (fora dos testes). Arquivo à parte, para o
        // QML dos testes não depender do módulo QtWayland.Compositor.
        if (Execucao.compositorDisponivel) {
            const c = Qt.createComponent("CompositorJogos.qml")
            if (c.status === Component.Ready)
                compositor = c.createObject(janela, { janela: janela, camada: camadaJogo })
            else
                console.warn("Compositor dos jogos indisponível:", c.errorString())
        }
    }
    property QtObject compositor: null
    // Desenvolvimento: "--abrir=<id>" abre um jogo da biblioteca ao iniciar.
    Timer {
        running: true; interval: 1000
        onTriggered: {
            for (const arg of Qt.application.arguments) {
                if (!arg.startsWith("--abrir=")) continue
                const i = Biblioteca.jogos.findIndex(j => j.id === arg.slice(8))
                if (i >= 0) janela.iniciarJogo(i)
            }
        }
    }
    property bool menuRapidoAberto: false
    // Diálogo do próprio Main (fechar jogo): { texto, textoOk, aoConfirmar }.
    property var dialogo: null
    property string tituloProvisorio: ""
    property bool energiaAberta: false
    // Onde a seleção estava na Home, para voltar ao mesmo lugar.
    property string selecaoHome: ""
    property string tileHome: ""

    // A troca acontece depois que a ação atual termina de ser distribuída;
    // senão a tela nova recebe o mesmo botão (ex.: o A que desbloqueou
    // confirmaria o atalho restaurado na Home).
    function irPara(nome) {
        energiaAberta = false
        menuRapidoAberto = false
        Qt.callLater(() => { janela.tela = nome })
    }

    // Modo repouso automático: depois do tempo escolhido em Configurações >
    // Modo repouso (padrão 10 min), a tela apaga. Ao acordar com o Home, vai
    // para o bloqueio (ou direto para a Home, se "Bloquear no modo repouso"
    // estiver desligado). Assim, depois de desbloquear, o bloqueio só volta
    // por Energia > Modo repouso ou por inatividade.
    // "--repouso-apos=<segundos>" muda o tempo (0 desliga), para testes.
    property int segundosAteRepouso: {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--repouso-apos=")) return parseInt(arg.slice(15))
        return Configuracoes.repousoAutomatico * 60
    }
    Timer {
        id: inatividade
        interval: Math.max(1, janela.segundosAteRepouso) * 1000
        // Com um jogo aberto não entra em repouso sozinho (o jogo pode estar
        // sendo jogado só com um controle que o shell não vê, ou num vídeo).
        running: janela.segundosAteRepouso > 0 && janela.tela !== "repouso" && janela.tela !== "primeiroBoot"
                 && janela.tela !== "" && !Execucao.rodando
        onTriggered: janela.irPara("repouso")
    }

    // Botão Home de qualquer tela desbloqueada volta para a Home; na Home,
    // com um jogo aberto, volta para o jogo. Segurar abre o menu rápido.
    Connections {
        target: Entrada
        function onAcionada(acao) {
            if (acao !== Entrada.Home && acao !== Entrada.HomeSegurado) return
            if (Teclado.aberto || AgentePolkit.pedindo || janela.tela === "repouso" || janela.tela === "primeiroBoot") return
            if (janela.menuRapidoAberto) { janela.menuRapidoAberto = false; return }
            if (acao === Entrada.HomeSegurado) {
                janela.energiaAberta = false
                janela.dialogo = null
                janela.menuRapidoAberto = true
                return
            }
            if (janela.tela === "bloqueio") return
            if (janela.tela === "home" && Execucao.rodando && janela.dialogo === null) janela.irPara("jogo")
            else janela.irPara("home")
        }
        function onAtividade() { if (inatividade.running) inatividade.restart() }
    }

    // Saída de emergência durante o desenvolvimento.
    Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }

    // Jogos e apps: as janelas deles entram aqui, no tamanho real da tela
    // (fora do palco, que é escalado). Fica por baixo do palco.
    Rectangle {
        id: camadaJogo
        objectName: "camadaJogo"
        anchors.fill: parent
        color: "black"
        visible: janela.tela === "jogo"
        // Até a janela do jogo aparecer.
        Text {
            anchors.centerIn: parent
            visible: !janela.compositor || janela.compositor.superficieAtual === null
            text: Execucao.rodando ? "Abrindo " + Execucao.nomeAtivo + "…" : ""
            color: "#EDEDF0"
            font.pixelSize: 28 * Math.min(janela.width / Theme.larguraReferencia, janela.height / Theme.alturaReferencia)
        }
    }
    onTelaChanged: if (tela === "jogo" && compositor) Qt.callLater(compositor.focarJogo)
    Connections {
        target: janela.compositor
        ignoreUnknownSignals: true
        function onSuperficieNova() { if (janela.tela === "jogo" && !janela.menuRapidoAberto) janela.compositor.focarJogo() }
    }
    onMenuRapidoAbertoChanged: if (!menuRapidoAberto && tela === "jogo" && compositor) Qt.callLater(compositor.focarJogo)

    // Com o jogo na frente, teclado e mouse vão para ele.
    Binding {
        target: Entrada
        property: "modoJogo"
        value: janela.tela === "jogo" && !janela.menuRapidoAberto && !AgentePolkit.pedindo
    }

    Connections {
        target: Execucao
        function onTerminou() { if (janela.tela === "jogo") janela.irPara("home") }
        function onFalhou(mensagem) {
            if (janela.tela === "jogo") janela.irPara("home")
            janela.dialogo = { texto: mensagem, textoOk: "", aoConfirmar: null }
        }
    }

    function iniciarJogo(indice) {
        const jogo = Biblioteca.jogos[indice]
        if (!jogo) return
        if (jogo.id === Execucao.idAtivo) { irPara("jogo"); return }
        const abrir = () => {
            if (!Execucao.iniciar(jogo.id)) return
            // O jogo vira o primeiro tile (último usado); a seleção vai junto.
            selecaoHome = "tile0"
            tileHome = "tile0"
            irPara("jogo")
        }
        if (Execucao.rodando) {
            dialogo = { texto: "Para abrir " + jogo.nome + ", " + Execucao.nomeAtivo
                               + " será fechado. Os dados não salvos serão perdidos.",
                        textoOk: "Fechar e abrir",
                        aoConfirmar: () => {
                            Execucao.fechar()
                            // Espera o anterior sair de vez antes de abrir o novo.
                            esperarFechar.aoFechar = abrir
                            esperarFechar.start()
                        } }
        } else abrir()
    }
    function fecharJogo() {
        dialogo = { texto: "Fechar o software?\nOs dados não salvos serão perdidos.", textoOk: "Fechar",
                    aoConfirmar: () => Execucao.fechar() }
    }
    Timer {
        id: esperarFechar
        property var aoFechar: null
        interval: 100; repeat: true
        onTriggered: if (!Execucao.rodando) { stop(); const f = aoFechar; aoFechar = null; if (f) f() }
    }

    Item {
        id: palco
        objectName: "palco"
        width: Theme.larguraReferencia
        height: Theme.alturaReferencia
        anchors.centerIn: parent
        scale: Math.min(janela.width / width, janela.height / height)
        // No jogo, o palco só aparece para o que fica por cima dele.
        visible: janela.tela !== "jogo" || janela.menuRapidoAberto || janela.dialogo !== null
                 || AgentePolkit.pedindo || Teclado.aberto

        Loader {
            id: carregador
            objectName: "carregador"
            anchors.fill: parent
            active: janela.tela !== "jogo"
            sourceComponent: ({
                primeiroBoot: telaPrimeiroBoot, bloqueio: telaBloqueio, repouso: telaRepouso, home: telaHome, provisoria: telaProvisoria, teste: telaTeste,
                configuracoes: telaConfiguracoes
            })[janela.tela] ?? telaHome
        }

        // Pedido de senha do polkit, por cima de tudo (menos do teclado).
        Loader {
            anchors.fill: parent
            active: AgentePolkit.pedindo
            z: 9
            sourceComponent: CartaoSenha {}
        }

        Loader {
            anchors.fill: parent
            active: Teclado.aberto
            z: 10
            sourceComponent: TecladoVirtual {}
        }

        Loader {
            anchors.fill: parent
            active: janela.menuRapidoAberto
            z: 8
            sourceComponent: MenuRapido {
                onFechar: janela.menuRapidoAberto = false
                onModoRepouso: janela.irPara("repouso")
            }
        }
        Loader {
            anchors.fill: parent
            active: janela.dialogo !== null
            z: 7
            sourceComponent: DialogoConfirmacao {
                texto: janela.dialogo.texto
                textoOk: janela.dialogo.textoOk
                onOk: { const f = janela.dialogo.aoConfirmar; janela.dialogo = null; if (f) f() }
                onCancelar: janela.dialogo = null
            }
        }

        Loader {
            anchors.fill: parent
            active: janela.energiaAberta
            sourceComponent: DialogoEnergia {
                onFechar: janela.energiaAberta = false
                onModoRepouso: janela.irPara("repouso")
            }
        }
    }

    Component {
        id: telaBloqueio
        TelaBloqueio {
            onDesbloqueado: janela.irPara("home")
            onAbrirDestaque: { janela.tituloProvisorio = "Novidades"; janela.irPara("provisoria") }
        }
    }
    Component {
        id: telaPrimeiroBoot
        TelaPrimeiroBoot { onConcluido: janela.irPara("home") }
    }
    Component {
        id: telaRepouso
        TelaRepouso { onAcordar: janela.irPara(Configuracoes.bloquearNoRepouso ? "bloqueio" : "home") }
    }
    Component {
        id: telaHome
        TelaHome {
            ativa: !janela.energiaAberta && !janela.menuRapidoAberto && janela.dialogo === null
            selecaoInicial: janela.selecaoHome
            selecaoTile: janela.tileHome
            onSelecaoMudou: (nome) => {
                janela.selecaoHome = nome
                if (nome.startsWith("tile")) janela.tileHome = nome
            }
            onAbrirAtalho: (id, nome) => {
                if (id === "energia") { janela.energiaAberta = true; return }
                if (id === "configuracoes") { janela.irPara("configuracoes"); return }
                janela.tituloProvisorio = nome
                janela.irPara("provisoria")
            }
            onIniciarJogo: (indice) => janela.iniciarJogo(indice)
            onFecharJogo: janela.fecharJogo()
            onAbrirUsuario: { janela.tituloProvisorio = "Página do usuário"; janela.irPara("provisoria") }
        }
    }
    Component {
        id: telaProvisoria
        TelaProvisoria {
            titulo: janela.tituloProvisorio
            onVoltar: janela.irPara("home")
        }
    }
    Component { id: telaTeste; TelaTeste {} }
    Component {
        id: telaConfiguracoes
        TelaConfiguracoes {
            onVoltar: janela.irPara("home")
            onTestarEntrada: janela.irPara("teste")
        }
    }

    // Posição do botão de confirmar forçada em Configurações > Controles.
    Binding {
        target: Entrada
        property: "layoutForcado"
        value: Configuracoes.valor("controles/layout", Configuracoes.revisao)
    }
}
