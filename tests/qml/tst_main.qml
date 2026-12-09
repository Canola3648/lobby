// Fase 0: a janela principal abre em 1280×720 com o fundo do tema.
import QtQuick
import QtTest
import Lobby.Shell

TestCase {
    name: "JanelaPrincipal"

    function initTestCase() { Usuario.primeiroBootConcluido = true; Configuracoes.restaurarPadroes() }

    Component {
        id: componenteMain
        Main {}
    }

    function test_tamanho_e_fundo() {
        const janela = createTemporaryObject(componenteMain, null)
        verify(janela, "a janela principal deve ser criada")
        compare(janela.width, 1280)
        compare(janela.height, 720)
        compare(janela.color, Qt.color("#2B2B2F"))
        compare(janela.title, "Lobby")
    }

    function test_fluxoBloqueioHomeRepouso() {
        const janela = createTemporaryObject(componenteMain, null)
        tryCompare(janela, "tela", "bloqueio")
        Entrada.acionar(Entrada.Confirmar)
        for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "home")
        // Energia > Modo repouso volta para o bloqueio.
        const home = findChild(janela.contentItem, "telaHome")
        verify(home)
        home.abrirAtalho("energia", "Energia")
        verify(janela.energiaAberta)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_repouso")
        Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "repouso")
        verify(!janela.energiaAberta)
        // Só o botão Home acorda; qualquer outro botão ou o mouse não.
        Entrada.acionar(Entrada.Confirmar)
        Entrada.acionar(Entrada.Voltar)
        mouseMove(janela.contentItem, 100, 100)
        mouseMove(janela.contentItem, 300, 200)
        wait(50)
        compare(janela.tela, "repouso")
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "bloqueio")
    }

    // Energia > Desligar e Reiniciar pedem ao logind (nos testes só anota).
    function test_energiaDesligarReiniciar() {
        const janela = createTemporaryObject(componenteMain, null)
        tryCompare(janela, "tela", "bloqueio")
        for (let i = 0; i < 4; ++i) Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "home")
        const home = findChild(janela.contentItem, "telaHome")
        home.abrirAtalho("energia", "Energia")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_repouso")
        Entrada.acionar(Entrada.Baixo)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName.startsWith("opcao_") && MotorFoco.atual.objectName !== "opcao_repouso")
        // Desligar fica embaixo de Modo repouso (direita); Reiniciar à esquerda.
        if (MotorFoco.atual.objectName !== "opcao_desligar") Entrada.acionar(Entrada.Direita)
        compare(MotorFoco.atual.objectName, "opcao_desligar")
        Entrada.acionar(Entrada.Confirmar)
        compare(EstadoSistema.ultimaEnergia(), "PowerOff")
        tryVerify(() => !janela.energiaAberta)
        home.abrirAtalho("energia", "Energia")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_repouso")
        Entrada.acionar(Entrada.Baixo)
        Entrada.acionar(Entrada.Esquerda)
        compare(MotorFoco.atual.objectName, "opcao_reiniciar")
        Entrada.acionar(Entrada.Confirmar)
        compare(EstadoSistema.ultimaEnergia(), "Reboot")
    }

    // "Começar" no fim do primeiro boot vai direto para a Home, não para o bloqueio.
    function test_primeiroBootVaiParaHome() {
        Usuario.primeiroBootConcluido = false
        const janela = createTemporaryObject(componenteMain, null)
        tryCompare(janela, "tela", "primeiroBoot")
        const pb = findChild(janela.contentItem, "telaPrimeiroBoot")
        verify(pb)
        pb.terminar()
        verify(Usuario.primeiroBootConcluido)
        wait(50)
        compare(janela.tela, "home")
    }

    function test_atalhoProvisorioEVoltar() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        findChild(janela.contentItem, "telaHome").abrirAtalho("loja", "Loja")
        tryCompare(janela, "tela", "provisoria")
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
        janela.tela = "provisoria"
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "home")
    }

    function test_voltaParaOndeSaiu() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        for (let i = 0; i < 2; ++i) Entrada.acionar(Entrada.Direita) // Jogo 3
        Entrada.acionar(Entrada.Baixo)
        verify(MotorFoco.atual.objectName.startsWith("atalho_"))
        while (MotorFoco.atual.objectName !== "atalho_loja")
            Entrada.acionar(Entrada.Esquerda)
        const atalho = MotorFoco.atual.objectName
        Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "provisoria")
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
        compare(MotorFoco.atual.objectName, atalho)
        // Subir ainda cai no jogo de onde desceu.
        Entrada.acionar(Entrada.Cima)
        compare(MotorFoco.atual.objectName, "tile2")
        // Perfil: volta selecionado no ícone do usuário.
        Entrada.acionar(Entrada.Cima)
        compare(MotorFoco.atual.objectName, "usuario")
        Entrada.acionar(Entrada.Confirmar)
        tryVerify(() => janela.tela !== "home")
        wait(50)
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
        compare(MotorFoco.atual.objectName, "usuario")
        Entrada.acionar(Entrada.Baixo)
        compare(MotorFoco.atual.objectName, "tile2")
    }

    function test_voltarNaHomeNaoBloqueia() {
        const janela = createTemporaryObject(componenteMain, null)
        Entrada.acionar(Entrada.Confirmar)
        for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "home")
        for (let i = 0; i < 4; ++i) { Entrada.acionar(Entrada.Voltar); wait(20); compare(janela.tela, "home") }
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "home")
        mouseClick(janela.contentItem, 640, 360, Qt.RightButton)
        tryCompare(janela, "tela", "home")
    }

    function test_repousoPorInatividade() {
        const janela = createTemporaryObject(componenteMain, null, { tela: "home", segundosAteRepouso: 1 })
        wait(600)
        Entrada.acionar(Entrada.Direita) // atividade reinicia a contagem
        wait(600)
        tryCompare(janela, "tela", "home")
        tryCompare(janela, "tela", "repouso", 2000)
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "bloqueio")
    }

    function test_repousoFechaDialogo() {
        const janela = createTemporaryObject(componenteMain, null, { tela: "home" })
        const home = findChild(janela.contentItem, "telaHome")
        MotorFoco.selecionar(findChild(home, "atalho_energia"))
        Entrada.acionar(Entrada.Confirmar)
        verify(janela.energiaAberta)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_repouso")
        Entrada.acionar(Entrada.Confirmar)
        verify(!janela.energiaAberta)
        tryCompare(janela, "tela", "repouso")
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "bloqueio")
        Entrada.acionar(Entrada.Confirmar)
        for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Confirmar)
        wait(50)
        tryCompare(janela, "tela", "home")
        verify(!janela.energiaAberta)
        compare(MotorFoco.atual.objectName, "atalho_energia")
    }

    // A no tile de um jogo fechado pergunta quem vai usar; A no cartão abre.
    function abrirPeloTile(janela) {
        Entrada.acionar(Entrada.Confirmar)
        verify(janela.escolhaJogo >= 0)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "cartaoUsuario")
        Entrada.acionar(Entrada.Confirmar)
    }

    // Segurar o Home abre o menu rápido; Home ou B fecham.
    function test_menuRapido() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        wait(30)
        Entrada.acionar(Entrada.HomeSegurado)
        verify(janela.menuRapidoAberto)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "rapido_repouso")
        verify(findChild(janela.contentItem, "horaMenuRapido").text !== "")
        Entrada.acionar(Entrada.Home)
        verify(!janela.menuRapidoAberto)
        wait(30)
        compare(janela.tela, "home")
        Entrada.acionar(Entrada.HomeSegurado)
        verify(janela.menuRapidoAberto)
        Entrada.acionar(Entrada.Voltar)
        verify(!janela.menuRapidoAberto)
        Entrada.acionar(Entrada.HomeSegurado)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "rapido_repouso")
        Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "repouso")
        verify(!janela.menuRapidoAberto)
    }

    // Critério da fase 5: abrir pela Home, voltar com Home e retomar.
    function test_jogoPelaHome() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        tryVerify(() => Biblioteca.jogos.length > 0)
        compare(Biblioteca.jogos[0].nome, "Jogo de teste")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        compare(findChild(janela.contentItem, "nomeJogo").text, "Jogo de teste")
        abrirPeloTile(janela)
        verify(Execucao.rodando)
        tryCompare(janela, "tela", "jogo")
        verify(Entrada.modoJogo)
        verify(findChild(janela.contentItem, "camadaJogo").visible)
        verify(!findChild(janela.contentItem, "palco").visible)
        // Home: volta para a Home com o jogo aberto no primeiro tile.
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "home")
        verify(!Entrada.modoJogo)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        verify(MotorFoco.atual.rodando)
        // Home de novo (ou A no tile) retoma.
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "jogo")
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "home")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "jogo")
        // Menu rápido por cima do jogo: o shell volta a ouvir os botões.
        Entrada.acionar(Entrada.HomeSegurado)
        verify(janela.menuRapidoAberto)
        verify(!Entrada.modoJogo)
        verify(findChild(janela.contentItem, "palco").visible)
        Entrada.acionar(Entrada.Voltar)
        verify(Entrada.modoJogo)
        // X fecha, com confirmação.
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "home")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        verify(findChild(janela.contentItem, "marcaRodando").visible)
        Entrada.acionar(Entrada.AcaoX)
        verify(janela.dialogo !== null)
        const dialogo = findChild(janela.contentItem, "dialogoConfirmacao")
        verify(dialogo)
        compare(findChild(dialogo, "subtitulo").text, "Os dados não salvos serão perdidos.")
        dialogo.ok()
        tryVerify(() => !Execucao.rodando, 3000)
        compare(janela.tela, "home")
    }

    // Fechar pela Home usando só o controle: X, ir até "Fechar" e A.
    function test_fecharJogoPeloControle() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        abrirPeloTile(janela)
        tryCompare(janela, "tela", "jogo")
        Entrada.acionar(Entrada.Home)
        tryCompare(janela, "tela", "home")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        Entrada.acionar(Entrada.AcaoX)
        // O foco começa em "Cancelar" (pedido do usuário): vai para "Fechar" e confirma.
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "botaoCancelar")
        Entrada.acionar(Entrada.Direita)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "botaoOk")
        Entrada.acionar(Entrada.Confirmar)
        verify(janela.dialogo === null)
        tryVerify(() => !Execucao.rodando, 3000)
        wait(50)
        compare(janela.tela, "home")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        verify(!MotorFoco.atual.rodando)
    }

    // O jogo saiu sozinho: volta para a Home.
    function test_jogoTerminaVoltaParaHome() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        abrirPeloTile(janela)
        tryCompare(janela, "tela", "jogo")
        Execucao.fechar()
        tryCompare(janela, "tela", "home", 3000)
        verify(!Entrada.modoJogo)
    }

    // B no "Quem vai usar" volta para a Home sem abrir nada; "+" leva a Usuários.
    function test_escolherUsuario() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        Entrada.acionar(Entrada.Confirmar)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "cartaoUsuario")
        Entrada.acionar(Entrada.Voltar)
        compare(janela.escolhaJogo, -1)
        verify(!Execucao.rodando)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        Entrada.acionar(Entrada.Confirmar)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "cartaoUsuario")
        Entrada.acionar(Entrada.Direita)
        compare(MotorFoco.atual.objectName, "adicionarUsuario")
        Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "configuracoes")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "secao_usuarios")
        verify(!Execucao.rodando)
    }

    // + num jogo abre as Opções do software; B fecha e volta ao tile.
    function test_opcoesDoJogo() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        Entrada.acionar(Entrada.Mais)
        verify(janela.opcoesJogo !== null)
        const opcoes = findChild(janela.contentItem, "opcoesJogo")
        verify(opcoes)
        compare(findChild(opcoes, "nomeOpcoes").text, "Jogo de teste")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "categoria_info")
        tryVerify(() => !opcoes.carregando, 5000)
        compare(opcoes.detalhes.comando, "sleep 60")
        Entrada.acionar(Entrada.Baixo)
        Entrada.acionar(Entrada.Baixo)
        compare(opcoes.categoria, "gerenciar")
        Entrada.acionar(Entrada.Direita)
        // Sem gamescope instalado a linha dele fica desativada e é pulada.
        compare(MotorFoco.atual.objectName, Biblioteca.gamescopeInstalado() ? "opcao_gamescope" : "opcao_apagar")
        Entrada.acionar(Entrada.Voltar)  // volta para a categoria
        compare(MotorFoco.atual.objectName, "categoria_gerenciar")
        Entrada.acionar(Entrada.Voltar)  // fecha
        verify(janela.opcoesJogo === null)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        // Em espaço vazio, + não abre nada.
        Entrada.acionar(Entrada.Direita)
        Entrada.acionar(Entrada.Mais)
        verify(janela.opcoesJogo === null)
    }

    // Sem luz de fundo (testes, monitor): brilho por software com véu.
    function test_brilhoPorSoftware() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        verify(Brilho.porSoftware)
        const veu = findChild(janela.contentItem, "veuBrilho")
        compare(Brilho.valor, 100)
        verify(!veu.visible)
        Brilho.definir(50)
        compare(Brilho.valor, 50)
        verify(veu.visible && veu.opacity > 0.2)
        Brilho.definir(0)
        compare(Brilho.valor, 20)   // nunca apaga de vez
        Brilho.definir(100)
        verify(!veu.visible)
    }

    // Captura: salva o PNG e mostra o aviso no canto.
    function test_captura() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "salva" }', janela.contentItem)
        spy.target = Capturas
        Brilho.definir(50)   // o véu do brilho não entra na foto
        Entrada.acionar(Entrada.Captura)
        spy.wait(3000)
        const arquivo = spy.signalArguments[0][0]
        verify(arquivo.endsWith(".png"))
        verify(arquivo.indexOf("/capturas/Lobby_") >= 0)
        const aviso = findChild(janela.contentItem, "avisoCaptura")
        verify(aviso.visible)
        compare(findChild(aviso, "textoAvisoCaptura").text, "Captura de tela salva em Imagens.")
        verify(findChild(janela.contentItem, "veuBrilho").visible)
        Brilho.definir(100)
    }

    // Segurar a captura sem gravação rodando (nada aberto): tira foto.
    function test_capturaSeguradaSemGravacao() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        verify(!Gravacao.gravando)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "salva" }', janela.contentItem)
        spy.target = Capturas
        Entrada.acionar(Entrada.CapturaSegurada)
        spy.wait(3000)
        verify(spy.signalArguments[0][0].endsWith(".png"))
    }

    // Galeria: a captura nova aparece; A abre o visualizador; X marca e apaga.
    function test_paginaDoUsuario() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        const home = findChild(janela.contentItem, "telaHome")
        home.abrirUsuario()
        tryCompare(janela, "tela", "usuario")
        const pagina = findChild(janela.contentItem, "telaUsuario")
        verify(pagina)
        compare(findChild(pagina, "tituloTela").text, "Página de " + Usuario.apelido)
        verify(/^LB-\d{4}-\d{4}-\d{4}$/.test(Usuario.idUsuario))
        tryVerify(() => findChild(pagina, "idUsuario") !== null)
        verify(findChild(pagina, "idUsuario").text.indexOf(Usuario.idUsuario) >= 0)
        // Configurações de amigos > Emitir novo ID do usuário.
        const antigo = Usuario.idUsuario
        MotorFoco.selecionar(findChild(pagina, "secao_configuracoes"))
        compare(pagina.secaoId, "configuracoes")
        tryVerify(() => findChild(pagina, "linha_amigos") !== null)
        findChild(pagina, "linha_amigos").confirmado()
        tryVerify(() => findChild(pagina, "linha_novoId") !== null)
        findChild(pagina, "linha_novoId").confirmado()
        verify(pagina.dialogo !== null)
        findChild(pagina, "dialogoConfirmacao").ok()
        verify(Usuario.idUsuario !== antigo)
        verify(/^LB-\d{4}-\d{4}-\d{4}$/.test(Usuario.idUsuario))
        pagina.fecharSubtela()
        // Apelido pela subtela.
        const apelido = Usuario.apelido
        findChild(pagina, "linha_apelido").confirmado()
        tryVerify(() => findChild(pagina, "campoApelido") !== null)
        findChild(pagina, "campoApelido").texto = "Teste"
        findChild(pagina, "salvarApelido").confirmado()
        compare(Usuario.apelido, "Teste")
        compare(pagina.totalSubtelas, 0)
        compare(findChild(pagina, "tituloTela").text, "Página de Teste")
        Usuario.apelido = apelido
        // B no menu volta para a Home, no ícone do usuário.
        pagina.irParaMenu()
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
    }

    function test_controles() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        findChild(janela.contentItem, "telaHome").abrirAtalho("controles", "Controles")
        tryCompare(janela, "tela", "controles")
        const tela = findChild(janela.contentItem, "telaControles")
        verify(findChild(tela, "semControles").visible)
        Entrada.conectarControle(901, Entrada.Xbox, "Controle A")
        Entrada.conectarControle(902, Entrada.PlayStation, "Controle B")
        compare(Entrada.controles.length, 2)
        compare(Entrada.controles[0].jogador, 1)
        compare(Entrada.controles[1].familia, "playstation")
        // Mudar ordem: o segundo aperta L + R primeiro e vira o jogador 1.
        findChild(tela, "botaoOrdem").confirmado()
        verify(Entrada.definindoOrdem)
        compare(Entrada.controles[0].jogador, 0)
        Entrada.botaoControle(902, Entrada.BotaoL, true)
        Entrada.botaoControle(902, Entrada.BotaoR, true)
        Entrada.botaoControle(902, Entrada.BotaoL, false)
        Entrada.botaoControle(902, Entrada.BotaoR, false)
        compare(Entrada.controles[0].id, 902)
        compare(Entrada.controles[0].jogador, 1)
        Entrada.acionar(Entrada.Confirmar)
        verify(!Entrada.definindoOrdem)
        compare(Entrada.controles[0].id, 902)
        compare(Entrada.controles[1].jogador, 2)
        compare(janela.tela, "controles")
        Entrada.desconectarControle(901)
        Entrada.desconectarControle(902)
        compare(Entrada.controles.length, 0)
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
    }

    function test_novidades() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        findChild(janela.contentItem, "telaHome").abrirAtalho("novidades", "Novidades")
        tryCompare(janela, "tela", "novidades")
        const tela = findChild(janela.contentItem, "telaNovidades")
        verify(tela.itens.length >= 4)   // o canal do Lobby vem junto
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "noticia0")
        Entrada.acionar(Entrada.Confirmar)
        compare(tela.modo, "noticia")
        compare(findChild(tela, "tituloNoticia").text, tela.itens[0].titulo)
        Entrada.acionar(Entrada.Voltar)
        compare(tela.modo, "lista")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "noticia0")
        // Lista de canais: A deixa de seguir o canal do Lobby.
        Entrada.acionar(Entrada.AcaoY)
        compare(tela.modo, "canais")
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "canal_lblaunch")
        const antes = tela.itens.length
        Entrada.acionar(Entrada.Confirmar)
        verify(tela.itens.length < antes)
        // A lista se refaz; a seleção volta para o mesmo canal.
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "canal_lblaunch" && MotorFoco.atual.modelData.seguindo === false)
        Entrada.acionar(Entrada.Confirmar)
        compare(tela.itens.length, antes)
        Entrada.acionar(Entrada.Voltar)
        compare(tela.modo, "lista")
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
    }

    function test_cartuchos() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        findChild(janela.contentItem, "telaHome").abrirAtalho("cartuchos", "Cartuchos digitais")
        tryCompare(janela, "tela", "cartuchos")
        const tela = findChild(janela.contentItem, "telaCartuchos")
        compare(tela.cartuchos.length, Biblioteca.jogos.length)
        verify(tela.cartuchos.length > 0)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "cartucho0")
        compare(findChild(tela, "nomeCartucho").text, Biblioteca.jogos[0].nome)
        Entrada.acionar(Entrada.AcaoY)
        verify(tela.porNome)
        verify(findChild(tela, "resumo").text.startsWith("Nome"))
        // + abre as Opções do software; B fecha e volta ao cartucho.
        Entrada.acionar(Entrada.Mais)
        verify(janela.opcoesJogo !== null)
        compare(janela.opcoesJogo.id, tela.atual.id)
        janela.opcoesJogo = null
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName.startsWith("cartucho"))
        // A pergunta quem vai usar.
        Entrada.acionar(Entrada.Confirmar)
        compare(Biblioteca.jogos[janela.escolhaJogo].id, tela.atual.id)
        janela.escolhaJogo = -1
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
    }

    function test_galeria() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        waitForRendering(janela.contentItem)
        const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "salva" }', janela.contentItem)
        spy.target = Capturas
        Entrada.acionar(Entrada.Captura)
        spy.wait(3000)
        const arquivo = spy.signalArguments[0][0]
        findChild(janela.contentItem, "telaHome").abrirAtalho("galeria", "Galeria")
        tryCompare(janela, "tela", "galeria")
        const galeria = findChild(janela.contentItem, "telaGaleria")
        tryVerify(() => galeria.itens.some(i => i.caminho === arquivo))
        compare(galeria.itens[0].caminho, arquivo)   // a mais nova primeiro
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "foto0")
        Entrada.acionar(Entrada.Confirmar)
        compare(galeria.vendo, 0)
        verify(findChild(galeria, "visualizador").visible)
        compare(findChild(galeria, "posicaoVisualizador").text, "1 / " + galeria.itens.length)
        // Captura nova com o visualizador aberto: continua na mesma foto.
        spy.clear()
        Entrada.acionar(Entrada.Captura)
        spy.wait(3000)
        const nova = spy.signalArguments[0][0]
        tryVerify(() => galeria.itens.some(i => i.caminho === nova))
        compare(galeria.itens[galeria.vendo].caminho, arquivo)
        compare(galeria.vendo, 1)
        verify(galeria.vendo >= 0)
        Entrada.acionar(Entrada.Voltar)
        compare(galeria.vendo, -1)
        verify(Galeria.apagar([nova]))
        tryVerify(() => !galeria.itens.some(i => i.caminho === nova))
        compare(janela.tela, "galeria")
        // Seleção múltipla: X entra, A marca, X pede para apagar.
        const total = galeria.itens.length
        Entrada.acionar(Entrada.AcaoX)
        verify(galeria.selecionando)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "foto0")
        Entrada.acionar(Entrada.Confirmar)
        compare(galeria.marcados, [arquivo])
        Entrada.acionar(Entrada.AcaoX)
        verify(galeria.dialogo !== null)
        findChild(galeria, "dialogoConfirmacao").ok()
        tryCompare(galeria.itens, "length", total - 1)
        verify(!galeria.selecionando)
        Entrada.acionar(Entrada.Voltar)
        tryCompare(janela, "tela", "home")
    }

    function test_tema() {
        compare(Theme.fundo, Qt.color("#2B2B2F"))
        compare(Theme.destaque, Qt.color("#58D8A4"))
    }
}
