// Fase 0: a janela principal abre em 1280×720 com o fundo do tema.
import QtQuick
import QtTest
import Aspis.Shell

TestCase {
    name: "JanelaPrincipal"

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
        compare(janela.tela, "bloqueio")
        Entrada.acionar(Entrada.Confirmar)
        for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Confirmar)
        compare(janela.tela, "home")
        // Energia > Modo repouso volta para o bloqueio.
        const home = findChild(janela.contentItem, "telaHome")
        verify(home)
        home.abrirAtalho("energia", "Energia")
        verify(janela.energiaAberta)
        tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_repouso")
        Entrada.acionar(Entrada.Confirmar)
        compare(janela.tela, "bloqueio")
        verify(!janela.energiaAberta)
    }

    function test_atalhoProvisorioEVoltar() {
        const janela = createTemporaryObject(componenteMain, null)
        janela.tela = "home"
        findChild(janela.contentItem, "telaHome").abrirAtalho("galeria", "Galeria")
        compare(janela.tela, "provisoria")
        Entrada.acionar(Entrada.Voltar)
        compare(janela.tela, "home")
        janela.tela = "provisoria"
        Entrada.acionar(Entrada.Home)
        compare(janela.tela, "home")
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
        compare(janela.tela, "provisoria")
        Entrada.acionar(Entrada.Voltar)
        compare(janela.tela, "home")
        compare(MotorFoco.atual.objectName, atalho)
        // Subir ainda cai no jogo de onde desceu.
        Entrada.acionar(Entrada.Cima)
        compare(MotorFoco.atual.objectName, "tile2")
        // Perfil: volta selecionado no ícone do usuário.
        Entrada.acionar(Entrada.Cima)
        compare(MotorFoco.atual.objectName, "usuario")
        Entrada.acionar(Entrada.Confirmar)
        compare(janela.tela, "provisoria")
        Entrada.acionar(Entrada.Voltar)
        compare(MotorFoco.atual.objectName, "usuario")
        Entrada.acionar(Entrada.Baixo)
        compare(MotorFoco.atual.objectName, "tile2")
    }

    function test_voltarNaHomeNaoBloqueia() {
        const janela = createTemporaryObject(componenteMain, null)
        Entrada.acionar(Entrada.Confirmar)
        for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Confirmar)
        compare(janela.tela, "home")
        for (let i = 0; i < 4; ++i) { Entrada.acionar(Entrada.Voltar); compare(janela.tela, "home") }
        Entrada.acionar(Entrada.Home)
        compare(janela.tela, "home")
        mouseClick(janela.contentItem, 640, 360, Qt.RightButton)
        compare(janela.tela, "home")
    }

    function test_bloqueiaPorInatividade() {
        const janela = createTemporaryObject(componenteMain, null, { tela: "home", segundosAteBloquear: 1 })
        wait(600)
        Entrada.acionar(Entrada.Direita) // atividade reinicia a contagem
        wait(600)
        compare(janela.tela, "home")
        tryCompare(janela, "tela", "bloqueio", 2000)
    }

    function test_tema() {
        compare(Theme.fundo, Qt.color("#2B2B2F"))
        compare(Theme.destaque, Qt.color("#58D8A4"))
    }
}
