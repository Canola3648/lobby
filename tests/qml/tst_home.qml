// Home: seleção inicial, rolagem estilo Netflix, atalhos e volta ao último jogo.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: raiz
    width: 1280; height: 720

    Component {
        id: componenteHome
        TelaHome {}
    }

    function jogos(n) {
        const lista = []
        for (let i = 0; i < n; ++i) lista.push({ nome: "Jogo " + (i + 1), cor: "#445566" })
        return lista
    }

    TestCase {
        name: "Home"
        when: windowShown

        function criar(n) {
            const home = createTemporaryObject(componenteHome, raiz, { jogos: raiz.jogos(n) })
            verify(home)
            return home
        }
        function filho(home, nome) { return findChild(home, nome) }

        function test_inicio() {
            const home = criar(3)
            compare(MotorFoco.atual, filho(home, "tile0"))
            compare(filho(home, "nomeJogo").text, "Jogo 1")
            compare(filho(home, "nomeAtalho").text, "")
        }

        function test_vaziosSaoSelecionaveisAteOFim() {
            const home = criar(3)
            const fileira = filho(home, "fileira")
            for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual, filho(home, "tile3"))
            compare(filho(home, "nomeJogo").text, "") // vazio não tem nome
            for (let i = 0; i < 20; ++i) Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual, filho(home, "tile11"))
            tryCompare(fileira, "contentX", fileira.contentWidth - fileira.width)
            // Confirmar num vazio não inicia nada.
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "iniciarJogo" }', raiz)
            spy.target = home
            Entrada.acionar(Entrada.Confirmar)
            compare(spy.count, 0)
        }

        // Toque: tocar no tile abre o jogo; arrastar a fileira rola sem abrir.
        function test_toqueTocaEArrasta() {
            const home = criar(14)
            const fileira = filho(home, "fileira")
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "iniciarJogo" }', raiz)
            spy.target = home
            const tile1 = filho(home, "tile1")
            const centro = tile1.mapToItem(raiz, tile1.width / 2, tile1.height / 2)
            touchEvent(raiz).press(0, raiz, centro.x, centro.y).commit()
            touchEvent(raiz).release(0, raiz, centro.x, centro.y).commit()
            tryCompare(spy, "count", 1)
            compare(spy.signalArguments[0][0], 1)
            compare(MotorFoco.atual, tile1)
            // Arrastar para a esquerda: a fileira anda e nenhum jogo abre.
            const y = centro.y
            let ev = touchEvent(raiz)
            ev.press(0, raiz, 900, y).commit()
            for (let x = 880; x >= 300; x -= 40) { wait(16); touchEvent(raiz).move(0, raiz, x, y).commit() }
            touchEvent(raiz).release(0, raiz, 300, y).commit()
            tryVerify(() => fileira.contentX > 200)
            compare(spy.count, 1)
            verify(!Entrada.cursorVisivel)
        }

        function test_fileiraCresceComMaisDe12Jogos() {
            compare(criar(0).totalTiles, 12)
            compare(criar(12).totalTiles, 12)
            const home = criar(14)
            compare(home.totalTiles, 14)
            for (let i = 0; i < 20; ++i) Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual, filho(home, "tile13"))
            compare(filho(home, "nomeJogo").text, "Jogo 14")
        }

        function test_rolagemNetflix() {
            const home = criar(12)
            const fileira = filho(home, "fileira")
            for (let i = 0; i < 3; ++i) Entrada.acionar(Entrada.Direita)
            compare(fileira.contentX, 0) // 4 inteiros visíveis: ainda não rola
            Entrada.acionar(Entrada.Direita) // 5º tile
            tryCompare(fileira, "contentX", 284)
            for (let i = 0; i < 10; ++i) Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual, filho(home, "tile11"))
            // Para com 60 px de margem depois do último tile.
            tryCompare(fileira, "contentX", fileira.contentWidth - fileira.width)
            const ultimo = filho(home, "tile11")
            compare(fileira.width - (ultimo.x + ultimo.width - fileira.contentX), 60)
            // Voltando, rola o mínimo para o tile caber com a margem esquerda.
            for (let i = 0; i < 11; ++i) Entrada.acionar(Entrada.Esquerda)
            tryCompare(fileira, "contentX", 0)
        }

        function test_atalhosEVolta() {
            const home = criar(12)
            Entrada.acionar(Entrada.Direita)
            Entrada.acionar(Entrada.Direita) // tile2
            Entrada.acionar(Entrada.Baixo)
            verify(MotorFoco.atual.objectName.startsWith("atalho_"))
            verify(filho(home, "nomeAtalho").text.length > 0)
            compare(filho(home, "nomeJogo").text, "")
            Entrada.acionar(Entrada.Direita)
            Entrada.acionar(Entrada.Direita)
            // Subir volta para o último jogo selecionado.
            Entrada.acionar(Entrada.Cima)
            compare(MotorFoco.atual, filho(home, "tile2"))
            // Do jogo para o usuário e de volta.
            Entrada.acionar(Entrada.Cima)
            compare(MotorFoco.atual, filho(home, "usuario"))
            Entrada.acionar(Entrada.Baixo)
            compare(MotorFoco.atual, filho(home, "tile2"))
        }

        function test_primeiroAtalhoNaoPulaParaCima() {
            const home = criar(3)
            MotorFoco.selecionar(filho(home, "atalho_navegador"))
            Entrada.acionar(Entrada.Esquerda)
            compare(MotorFoco.atual, filho(home, "atalho_navegador"))
        }

        function test_confirmarAtalho() {
            const home = criar(3)
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "abrirAtalho" }', raiz)
            spy.target = home
            MotorFoco.selecionar(filho(home, "atalho_energia"))
            Entrada.acionar(Entrada.Confirmar)
            compare(spy.count, 1)
            compare(spy.signalArguments[0][0], "energia")
        }

        function test_mouseRolaComARoda() {
            const home = criar(12)
            const fileira = filho(home, "fileira")
            mouseWheel(fileira, 300, 100, 0, -120)
            tryCompare(fileira, "contentX", 284)
            mouseWheel(fileira, 300, 100, 0, 120)
            tryCompare(fileira, "contentX", 0)
        }
    }
}
