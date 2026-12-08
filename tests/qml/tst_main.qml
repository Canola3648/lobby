// Fase 0: a janela principal abre em 1280×720 com o fundo do tema.
import QtQuick
import QtTest
import Aspis.Shell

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
        compare(janela.title, "Aspis")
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
        findChild(janela.contentItem, "telaHome").abrirAtalho("galeria", "Galeria")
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
        while (MotorFoco.atual.objectName !== "atalho_galeria")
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
        tryCompare(janela, "tela", "provisoria")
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
        Entrada.acionar(Entrada.Confirmar)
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
        Entrada.acionar(Entrada.AcaoX)
        verify(janela.dialogo !== null)
        const dialogo = findChild(janela.contentItem, "dialogoConfirmacao")
        verify(dialogo)
        dialogo.ok()
        tryVerify(() => !Execucao.rodando, 3000)
        compare(janela.tela, "home")
    }

    // O jogo saiu sozinho: volta para a Home.
    function test_jogoTerminaVoltaParaHome() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tile0")
        Entrada.acionar(Entrada.Confirmar)
        tryCompare(janela, "tela", "jogo")
        Execucao.fechar()
        tryCompare(janela, "tela", "home", 3000)
        verify(!Entrada.modoJogo)
    }

    function test_tema() {
        compare(Theme.fundo, Qt.color("#2B2B2F"))
        compare(Theme.destaque, Qt.color("#58D8A4"))
    }
}
