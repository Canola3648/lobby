// Janela principal do shell. O conteúdo é desenhado em 1280×720 (resolução
// do mockup) e escalado para a tela, mantendo a proporção.
import QtQuick
import QtQuick.Window
import QtQuick.Effects

Window {
    id: janela
    objectName: "janelaPrincipal"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia
    visible: true
    title: "Lobby"
    color: Theme.fundo

    // Tela atual: primeiroBoot, bloqueio, repouso, home, configuracoes, usuario, galeria, jogo, provisoria ou teste. "--tela=home" pula o bloqueio.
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
    // Desenvolvimento: "--abrir=<id>" abre um jogo da biblioteca ao iniciar
    // ("--abrir=lblaunch-browser" abre o Navegador).
    Timer {
        running: true; interval: 1000
        onTriggered: {
            for (const arg of Qt.application.arguments) {
                if (!arg.startsWith("--abrir=")) continue
                if (arg === "--abrir=lblaunch-browser") { janela.abrirNavegador(""); continue }
                const i = Biblioteca.jogos.findIndex(j => j.id === arg.slice(8))
                if (i >= 0) janela.abrirJogo(i)
            }
        }
    }
    property bool menuRapidoAberto: false
    // "Quem vai usar o software?" (índice do jogo a abrir) e Opções do software (o jogo).
    property int escolhaJogo: -1
    property var opcoesJogo: null
    // Seção para abrir nas Configurações (ex.: o "+" do "Quem vai usar").
    property string secaoConfiguracoes: ""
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
        escolhaJogo = -1
        opcoesJogo = null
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
            if (Teclado.aberto || Entrada.cartaoAberto || janela.tela === "repouso" || janela.tela === "primeiroBoot") return
            if (janela.menuRapidoAberto) { janela.menuRapidoAberto = false; return }
            if (acao === Entrada.HomeSegurado) {
                janela.energiaAberta = false
                janela.dialogo = null
                janela.escolhaJogo = -1
                janela.opcoesJogo = null
                janela.menuRapidoAberto = true
                return
            }
            if (janela.tela === "bloqueio") return
            if (janela.tela === "home" && Execucao.rodando && janela.dialogo === null && janela.escolhaJogo < 0
                    && janela.opcoesJogo === null) janela.irPara("jogo")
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
    onTelaChanged: {
        if (tela === "jogo" && compositor) Qt.callLater(compositor.focarJogo)
        talvezPedirSenhaOnline()
    }
    Connections {
        target: janela.compositor
        ignoreUnknownSignals: true
        function onSuperficieNova() { if (janela.tela === "jogo" && !janela.menuRapidoAberto) janela.compositor.focarJogo() }
    }
    onMenuRapidoAbertoChanged: if (!menuRapidoAberto && tela === "jogo" && compositor) Qt.callLater(compositor.focarJogo)

    // Só o software na frente recebe o controle: com o Lobby na frente (Home,
    // menus, teclado, senha), o software aberto fica suspenso, como no console.
    // Retoma na hora; suspende só se o Lobby continuar na frente por 250 ms
    // (ao abrir, a tela "jogo" chega um pouco depois do processo).
    readonly property bool deveSuspender: Execucao.rodando && !Entrada.modoJogo
    onDeveSuspenderChanged: {
        if (deveSuspender) atrasoSuspensao.restart()
        else { atrasoSuspensao.stop(); Execucao.suspenso = false }
    }
    Timer { id: atrasoSuspensao; interval: 250; onTriggered: Execucao.suspenso = janela.deveSuspender }

    // Com o jogo na frente, teclado e mouse vão para ele.
    Binding {
        target: Entrada
        property: "modoJogo"
        value: janela.tela === "jogo" && !janela.menuRapidoAberto && !Entrada.cartaoAberto && !Teclado.aberto
    }

    // O navegador pede texto: o teclado virtual do shell abre por cima dele.
    Connections {
        target: TecladoRemoto
        function onPedido(pergunta, texto, senha) {
            campoRemoto.pergunta = pergunta || "Insira o texto."
            campoRemoto.texto = texto
            campoRemoto.senha = senha
            Teclado.abrir(campoRemoto)
        }
    }
    QtObject {
        id: campoRemoto
        property string texto
        property string pergunta
        property bool senha
        property int maximo: 2048
        function aplicar(novo) { TecladoRemoto.responder(novo) }
    }
    Connections {
        target: Teclado
        // Fechou sem OK: o navegador recebe "cancelado".
        function onAbertoChanged() {
            if (Teclado.aberto) return
            if (TecladoRemoto.pedindo) TecladoRemoto.cancelar()
            if (janela.tela === "jogo" && janela.compositor) Qt.callLater(janela.compositor.focarJogo)
        }
    }

    Connections {
        target: Desempenho
        function onFalhou(mensagem) { janela.dialogo = { texto: mensagem, textoOk: "", aoConfirmar: null } }
    }
    Connections {
        target: Execucao
        function onTerminou() { if (janela.tela === "jogo") janela.irPara("home") }
        function onFalhou(mensagem) {
            if (janela.tela === "jogo") janela.irPara("home")
            janela.dialogo = { texto: mensagem, textoOk: "", aoConfirmar: null }
        }
    }

    // Só um software aberto por vez. A no tile: o jogo aberto volta direto;
    // com outro aberto, primeiro a tela de fechar o software em uso; depois
    // (ou sem nada aberto) a pergunta de quem vai usar.
    function iniciarJogo(indice) {
        const jogo = Biblioteca.jogos[indice]
        if (!jogo) return
        if (jogo.id === Execucao.idAtivo) { irPara("jogo"); return }
        trocarPara(() => { escolhaJogo = indice })
    }
    function abrirJogo(indice) {
        const jogo = Biblioteca.jogos[indice]
        if (!jogo) return
        trocarPara(() => {
            if (!Execucao.iniciar(jogo.id)) return
            // O jogo vira o primeiro tile (último usado); a seleção vai junto.
            selecaoHome = "tile0"
            tileHome = "tile0"
            irPara("jogo")
        })
    }
    // Navegador (processo à parte): ocupa o lugar do jogo, como um software.
    function abrirNavegador(endereco) {
        if (Execucao.idAtivo === "lblaunch-browser" && !endereco) { irPara("jogo"); return }
        trocarPara(() => { if (Execucao.iniciarNavegador(endereco ?? "")) irPara("jogo") })
    }
    // Ícone e cor do software aberto, para os diálogos.
    function softwareAtivo() {
        if (Execucao.idAtivo === "lblaunch-browser")
            return { icone: "qrc:/lblaunch/icones/navegador.svg", cor: Theme.fundo }
        const jogo = Biblioteca.jogos.find(j => j.id === Execucao.idAtivo)
        return { icone: jogo?.icone ?? "", cor: jogo?.cor ?? Theme.fundo }
    }
    // Abre na hora ou, com outro software aberto, mostra antes a tela de
    // fechar o software em uso: confirmou, fecha e abre; cancelou, nada muda.
    function trocarPara(abrir) {
        if (Execucao.rodando || esperarFechar.running) {
            if (esperarFechar.running) { esperarFechar.aoFechar = abrir; return }
            perguntarFechar(() => {
                esperarFechar.aoFechar = abrir
                Execucao.fechar()
                // Espera o anterior sair de vez antes de abrir o novo.
                esperarFechar.start()
            })
        } else abrir()
    }
    function fecharJogo() { perguntarFechar(() => Execucao.fechar()) }
    function perguntarFechar(aoConfirmar) {
        const ativo = softwareAtivo()
        dialogo = { texto: "Fechar o software em uso?", subtitulo: "Os dados não salvos serão perdidos.",
                    textoOk: "Fechar", imagem: ativo.icone, corImagem: ativo.cor,
                    aoConfirmar: aoConfirmar }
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
                 || Entrada.cartaoAberto || Teclado.aberto

        Loader {
            id: carregador
            objectName: "carregador"
            anchors.fill: parent
            active: janela.tela !== "jogo"
            // Home desfocada por baixo do "Quem vai usar" e das Opções.
            layer.enabled: janela.escolhaJogo >= 0 || janela.opcoesJogo !== null
            layer.effect: MultiEffect { blurEnabled: true; blur: 0.7; blurMax: 40; brightness: -0.15 }
            sourceComponent: ({
                primeiroBoot: telaPrimeiroBoot, bloqueio: telaBloqueio, repouso: telaRepouso, home: telaHome, provisoria: telaProvisoria, teste: telaTeste,
                configuracoes: telaConfiguracoes, galeria: telaGaleria, usuario: telaUsuario, controles: telaControles, novidades: telaNovidades,
                cartuchos: telaCartuchos
            })[janela.tela] ?? telaHome
        }

        // Pedido de senha do polkit, por cima de tudo (menos do teclado).
        Loader {
            anchors.fill: parent
            active: AgentePolkit.pedindo
            z: 9
            sourceComponent: CartaoSenha {
                id: cartaoPolkit
                mensagem: AgentePolkit.mensagem
                instrucao: AgentePolkit.usuario === "root" ? "Digite a senha do root."
                                                           : "Digite a senha de " + AgentePolkit.usuario + "."
                conferindo: AgentePolkit.conferindo
                onEnviada: (senha) => AgentePolkit.responder(senha)
                onCancelada: AgentePolkit.cancelar()
                Connections { target: AgentePolkit; function onSenhaErrada() { cartaoPolkit.errou() } }
            }
        }

        // Entrar no Serviço online: senha do usuário, uma vez por boot.
        Loader {
            anchors.fill: parent
            active: janela.pedindoSenhaOnline && !AgentePolkit.pedindo
            z: 8
            sourceComponent: CartaoSenha {
                id: cartaoOnline
                objectName: "cartaoSenhaOnline"
                titulo: janela.senhaAntigaOnline ? "Senha antiga" : "Serviço online"
                mensagem: janela.senhaAntigaOnline
                          ? "A senha deste usuário mudou. Digite a senha antiga uma vez para atualizar o seu cofre de conversas."
                          : Social.cofreExiste ? "Entre para ficar online e conversar com seus amigos."
                                               : "Para conversar com seus amigos, entre com a senha deste usuário. Ela também protege o seu cofre de conversas."
                instrucao: janela.senhaAntigaOnline ? "" : "Digite a senha de " + Usuario.login + "."
                pergunta: janela.senhaAntigaOnline ? "Insira a senha antiga." : "Insira a sua senha."
                textoCancelar: "Agora não"
                conferindo: Social.abrindo
                onEnviada: (senha) => janela.senhaAntigaOnline ? Social.entrarComSenhaAntiga(senha) : Social.entrar(senha)
                onCancelada: { janela.pedindoSenhaOnline = false; janela.senhaAntigaOnline = false }
                Connections {
                    target: Social
                    function onSenhaErrada(mensagem) { cartaoOnline.errou(mensagem) }
                    function onPrecisaSenhaAntiga() { janela.senhaAntigaOnline = true; cartaoOnline.limpar() }
                }
            }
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
            active: janela.escolhaJogo >= 0
            z: 6
            sourceComponent: EscolherUsuario {
                onEscolhido: { const i = janela.escolhaJogo; janela.escolhaJogo = -1; janela.abrirJogo(i) }
                onFechar: janela.escolhaJogo = -1
                onAdicionarUsuario: { janela.secaoConfiguracoes = "usuarios"; janela.irPara("configuracoes") }
            }
        }
        Loader {
            anchors.fill: parent
            active: janela.opcoesJogo !== null
            z: 6
            sourceComponent: OpcoesJogo {
                jogo: janela.opcoesJogo
                onFechar: janela.opcoesJogo = null
                onAvisar: (texto) => janela.dialogo = { texto: texto, textoOk: "", aoConfirmar: null }
            }
        }
        Loader {
            anchors.fill: parent
            active: janela.dialogo !== null
            z: 7
            sourceComponent: DialogoConfirmacao {
                texto: janela.dialogo.texto
                textoOk: janela.dialogo.textoOk
                subtitulo: janela.dialogo.subtitulo ?? ""
                imagem: janela.dialogo.imagem ?? ""
                corImagem: janela.dialogo.corImagem ?? "transparent"
                focoNoOk: janela.dialogo.focoNoOk ?? false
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
            onAbrirDestaque: janela.irPara("novidades")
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
            ativa: !Entrada.cartaoAberto && !janela.energiaAberta && !janela.menuRapidoAberto && janela.dialogo === null
                   && janela.escolhaJogo < 0 && janela.opcoesJogo === null
            selecaoInicial: janela.selecaoHome
            selecaoTile: janela.tileHome
            onSelecaoMudou: (nome) => {
                janela.selecaoHome = nome
                if (nome.startsWith("tile")) janela.tileHome = nome
            }
            onAbrirAtalho: (id, nome) => {
                if (id === "energia") { janela.energiaAberta = true; return }
                if (id === "configuracoes") { janela.irPara("configuracoes"); return }
                if (id === "navegador") { janela.abrirNavegador(""); return }
                if (["galeria", "controles", "novidades", "cartuchos"].indexOf(id) >= 0) { janela.irPara(id); return }
                janela.tituloProvisorio = nome
                janela.irPara("provisoria")
            }
            onIniciarJogo: (indice) => janela.iniciarJogo(indice)
            onFecharJogo: janela.fecharJogo()
            onAbrirOpcoes: (indice) => janela.opcoesJogo = Biblioteca.jogos[indice] ?? null
            onAbrirUsuario: janela.irPara("usuario")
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
    Component { id: telaGaleria; TelaGaleria { onVoltar: janela.irPara("home") } }
    Component {
        id: telaCartuchos
        TelaCartuchos {
            ativa: !Entrada.cartaoAberto && !janela.menuRapidoAberto && janela.dialogo === null && janela.escolhaJogo < 0 && janela.opcoesJogo === null
            onVoltar: janela.irPara("home")
            onIniciarJogo: (indice) => janela.iniciarJogo(indice)
            onAbrirOpcoes: (indice) => janela.opcoesJogo = Biblioteca.jogos[indice] ?? null
        }
    }
    Component {
        id: telaNovidades
        TelaNovidades {
            onVoltar: janela.irPara("home")
            onAbrirEndereco: (endereco) => janela.abrirNavegador(endereco)
        }
    }
    Component {
        id: telaControles
        TelaControles { onVoltar: janela.irPara("home") }
    }
    Component {
        id: telaUsuario
        TelaUsuario { onVoltar: janela.irPara("home") }
    }
    Component {
        id: telaConfiguracoes
        TelaConfiguracoes {
            secaoInicial: janela.secaoConfiguracoes
            Component.onCompleted: janela.secaoConfiguracoes = ""
            onVoltar: janela.irPara("home")
            onTestarEntrada: janela.irPara("teste")
        }
    }

    // Brilho por software (monitor sem luz de fundo controlável): véu por
    // cima de tudo, inclusive do jogo. Não recebe cliques.
    Rectangle {
        objectName: "veuBrilho"
        anchors.fill: parent
        z: 100
        color: "black"
        opacity: Brilho.veu
        visible: opacity > 0 && !janela.capturando
    }

    // --- Serviço online ------------------------------------------------------
    // A senha do usuário abre o cofre do TermChat: o cartão aparece sozinho
    // uma vez por boot, ao chegar na Home; "Agora não" deixa offline até a
    // Página do usuário pedir de novo.
    property bool pedindoSenhaOnline: false
    Binding { target: Entrada; property: "cartaoAberto"; value: AgentePolkit.pedindo || janela.pedindoSenhaOnline }
    property bool senhaAntigaOnline: false
    function talvezPedirSenhaOnline() {
        if (tela !== "home" || Social.estado !== "trancado" || Social.jaPerguntouNesteBoot()) return
        Social.marcarPerguntado()
        pedindoSenhaOnline = true
    }
    Connections {
        target: Social
        function onEstadoChanged() {
            if (Social.estado !== "trancado") janela.pedindoSenhaOnline = false
            janela.talvezPedirSenhaOnline()
        }
        function onEntradaPedida() { if (Social.estado === "trancado") janela.pedindoSenhaOnline = true }
        function onEntrou() { janela.pedindoSenhaOnline = false; janela.senhaAntigaOnline = false }
    }

    // --- Captura de tela -----------------------------------------------------
    // Botão de captura do controle, View + LB ou Print Screen, em qualquer
    // tela (também no jogo). A foto é da tela composta, sem o véu do brilho.
    property bool capturando: false
    function capturar() {
        if (tela === "repouso" || Capturas.salvando) return
        capturando = true
        Capturas.capturar(janela, tela === "jogo" ? Execucao.idAtivo : "")
        capturando = false
    }
    // Segurar a captura: últimos 30 s em vídeo (Vídeos). Sem gravação
    // rodando (nada aberto, opção desligada ou sem wf-recorder), tira foto.
    function gravarVideo() {
        if (tela === "repouso") return
        if (Gravacao.salvando) return
        if (!Gravacao.gravando || !Gravacao.salvar(Execucao.idAtivo)) janela.capturar()
    }
    Binding {
        target: Gravacao
        property: "ligada"
        value: Execucao.rodando && Configuracoes.valor("captura/gravarVideo", Configuracoes.revisao)
    }
    Connections {
        target: Entrada
        function onAcionada(acao) {
            if (acao === Entrada.Captura) janela.capturar()
            else if (acao === Entrada.CapturaSegurada) janela.gravarVideo()
        }
    }
    Connections {
        target: Gravacao
        function onSalvo(arquivo, miniatura) { avisoCaptura.mostrar(miniatura, "Vídeo dos últimos 30 segundos salvo em Vídeos.") }
        function onFalhou(mensagem) { avisoCaptura.mostrar("", mensagem) }
    }
    Connections {
        target: Capturas
        function onSalva(arquivo) { avisoCaptura.mostrar(arquivo, "Captura de tela salva em Imagens.") }
        function onFalhou(mensagem) { avisoCaptura.mostrar("", mensagem) }
    }
    // Aviso rápido no canto, por cima de tudo (no tamanho do palco).
    Item {
        width: Theme.larguraReferencia
        height: Theme.alturaReferencia
        anchors.centerIn: parent
        scale: palco.scale
        z: 90
        Rectangle {
            id: avisoCaptura
            objectName: "avisoCaptura"
            property string arquivo: ""
            property string texto: ""
            function mostrar(a, t) { arquivo = a; texto = t; visible = true; opacity = 1; sumir.restart() }
            x: 28; y: parent.height - height - 84
            width: linhaAviso.width + 28; height: 92
            radius: 8
            color: Theme.cartao
            border { color: Theme.linha; width: 1 }
            visible: false
            Behavior on opacity { NumberAnimation { duration: 250 } }
            onOpacityChanged: if (opacity === 0) visible = false
            Timer { id: sumir; interval: 3000; onTriggered: avisoCaptura.opacity = 0 }
            Row {
                id: linhaAviso
                x: 14; anchors.verticalCenter: parent.verticalCenter
                spacing: 14
                Image {
                    visible: avisoCaptura.arquivo !== ""
                    width: 113; height: 64
                    sourceSize: Qt.size(226, 128)
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    cache: false
                    source: avisoCaptura.arquivo !== "" ? "file://" + avisoCaptura.arquivo : ""
                }
                Text {
                    objectName: "textoAvisoCaptura"
                    anchors.verticalCenter: parent.verticalCenter
                    text: avisoCaptura.texto
                    color: Theme.texto
                    font.pixelSize: 17
                }
            }
        }
    }

    // Posição do botão de confirmar forçada em Configurações > Controles.
    Binding {
        target: Entrada
        property: "layoutForcado"
        value: Configuracoes.valor("controles/layout", Configuracoes.revisao)
    }
}
