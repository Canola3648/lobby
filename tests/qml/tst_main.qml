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

    function test_tema() {
        compare(Theme.fundo, Qt.color("#2B2B2F"))
        compare(Theme.destaque, Qt.color("#58D8A4"))
    }
}
