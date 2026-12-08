// Rodapé: glifos e silhueta trocam com o dispositivo; controle tem prioridade.
import QtQuick
import QtTest
import Aspis.Shell

Item {
    id: raiz
    width: 1280; height: 720

    Rodape {
        id: rodape
        dicas: [{ botao: "B", texto: "Voltar" }, { botao: "A", texto: "OK" }]
    }

    TestCase {
        name: "Rodape"
        when: windowShown

        function glifo(botao) {
            const dica = findChild(rodape, "dica_" + botao)
            return findChild(dica, "glifo").children[0].text
        }
        function silhueta() { return String(findChild(rodape, "silhueta").source) }

        function cleanup() {
            Entrada.desconectarControle(101)
            Entrada.desconectarControle(102)
            Entrada.layoutForcado = Entrada.LayoutAuto
        }

        function test_semControleMostraTeclado() {
            compare(Entrada.nomeDispositivo, "teclado")
            compare(glifo("A"), "Enter")
            compare(glifo("B"), "Esc")
            verify(silhueta().endsWith("teclado.svg"))
        }

        function test_trocaComControle() {
            Entrada.conectarControle(101, Entrada.PlayStation)
            compare(glifo("A"), "✕")
            verify(silhueta().endsWith("playstation.svg"))
            Entrada.conectarControle(102, Entrada.Nintendo)
            compare(glifo("A"), "A")
            compare(glifo("B"), "B")
            verify(silhueta().endsWith("nintendo.svg"))
            // Comando no PlayStation: o rodapé volta para ele.
            Entrada.botaoControle(101, Entrada.FaceCima, true)
            verify(silhueta().endsWith("playstation.svg"))
            // Teclado com controle conectado não troca o rodapé.
            keyClick(Qt.Key_Escape)
            compare(Entrada.nomeDispositivo, "playstation")
        }

        function test_layoutForcado() {
            Entrada.conectarControle(101, Entrada.Xbox)
            compare(glifo("A"), "A")
            Entrada.layoutForcado = Entrada.ConfirmaADireita
            compare(glifo("A"), "B")
            compare(glifo("B"), "A")
        }

        function test_imagensCarregam() {
            for (const d of [Entrada.Xbox, Entrada.PlayStation, Entrada.Nintendo, Entrada.Generico]) {
                Entrada.conectarControle(101, d)
                tryCompare(findChild(rodape, "silhueta"), "status", Image.Ready)
            }
        }
    }
}
