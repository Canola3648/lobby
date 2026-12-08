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

    function test_tema() {
        compare(Theme.fundo, Qt.color("#2B2B2F"))
        compare(Theme.destaque, Qt.color("#58D8A4"))
    }
}
