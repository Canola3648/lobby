// Tela de bloqueio: Continuar, três toques no mesmo botão e Voltar.
import QtQuick
import QtTest
import Aspis.Shell

Item {
    id: raiz
    width: 1280; height: 720

    Component { id: componenteBloqueio; TelaBloqueio {} }

    TestCase {
        name: "Bloqueio"
        when: windowShown

        function criar() {
            const t = createTemporaryObject(componenteBloqueio, raiz)
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "desbloqueado" }', raiz)
            spy.target = t
            return [t, spy]
        }

        function test_tresToquesNoMesmoBotao() {
            const [t, spy] = criar()
            compare(t.etapa, 0)
            Entrada.acionar(Entrada.Confirmar)
            compare(t.etapa, 1)
            Entrada.acionar(Entrada.AcaoX)
            Entrada.acionar(Entrada.AcaoX)
            compare(t.toques, 2)
            Entrada.acionar(Entrada.Confirmar) // outro botão recomeça a contagem
            compare(t.toques, 1)
            Entrada.acionar(Entrada.Confirmar)
            Entrada.acionar(Entrada.Confirmar)
            compare(spy.count, 1)
        }

        function test_voltar() {
            const [t, spy] = criar()
            Entrada.acionar(Entrada.Confirmar)
            Entrada.acionar(Entrada.Direita)
            Entrada.acionar(Entrada.Voltar)
            compare(t.etapa, 0)
            compare(t.toques, 0)
            compare(spy.count, 0)
        }

        function test_emDestaque() {
            const [t] = criar()
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "abrirDestaque" }', raiz)
            spy.target = t
            Entrada.acionar(Entrada.AcaoY)
            compare(spy.count, 1)
        }

        function test_mouse() {
            const [t, spy] = criar()
            mouseClick(findChild(t, "botaoHomeParado"))
            compare(t.etapa, 1)
            const botao = findChild(t, "botaoHomeDesbloqueio")
            mouseClick(botao); mouseClick(botao); mouseClick(botao)
            compare(spy.count, 1)
        }
    }
}
