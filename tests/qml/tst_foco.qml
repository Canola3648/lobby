// Motor de foco: navegação espacial numa grade, itens invisíveis e escopo.
import QtQuick
import QtTest
import Aspis.Shell

Item {
    id: raiz
    width: 800; height: 600

    // Grade 3x3 de 100x100 com espaço de 20.
    Repeater {
        id: grade
        model: 9
        AreaFocavel {
            required property int index
            objectName: "a" + index
            x: 20 + (index % 3) * 120
            y: 20 + Math.floor(index / 3) * 120
            width: 100; height: 100
        }
    }

    // Item à direita, desalinhado: só deve ser alcançado pela linha mais próxima.
    AreaFocavel { id: distante; x: 600; y: 260; width: 100; height: 100 }

    Item {
        id: dialogo
        AreaFocavel { id: d0; x: 300; y: 450; width: 80; height: 40; inicial: true }
        AreaFocavel { id: d1; x: 400; y: 450; width: 80; height: 40 }
    }

    TestCase {
        name: "MotorFoco"
        when: windowShown

        function a(i) { return grade.itemAt(i) }

        function init() {
            MotorFoco.escopo = null
            MotorFoco.selecionar(a(0))
            for (let i = 0; i < 9; ++i) { a(i).visible = true; a(i).habilitado = true }
        }

        function test_grade() {
            verify(MotorFoco.mover(Entrada.Direita)); compare(MotorFoco.atual, a(1))
            verify(MotorFoco.mover(Entrada.Baixo)); compare(MotorFoco.atual, a(4))
            verify(MotorFoco.mover(Entrada.Esquerda)); compare(MotorFoco.atual, a(3))
            verify(MotorFoco.mover(Entrada.Cima)); compare(MotorFoco.atual, a(0))
            verify(a(0).selecionado)
            verify(!a(3).selecionado)
        }

        function test_borda() {
            verify(!MotorFoco.mover(Entrada.Cima))
            verify(!MotorFoco.mover(Entrada.Esquerda))
            compare(MotorFoco.atual, a(0))
        }

        function test_pulaInvisivelEDesabilitado() {
            a(1).visible = false
            verify(MotorFoco.mover(Entrada.Direita)); compare(MotorFoco.atual, a(2))
            MotorFoco.selecionar(a(0))
            a(3).habilitado = false
            verify(MotorFoco.mover(Entrada.Baixo)); compare(MotorFoco.atual, a(6))
        }

        function test_ladosSoNaMesmaFaixa() {
            MotorFoco.selecionar(a(5)) // linha do meio: "distante" está fora da faixa
            verify(!MotorFoco.mover(Entrada.Direita))
            MotorFoco.selecionar(a(8)) // última linha: mesma faixa
            verify(MotorFoco.mover(Entrada.Direita)); compare(MotorFoco.atual, distante)
        }

        function test_vizinhoFixo() {
            a(4).cima = a(8)
            MotorFoco.selecionar(a(4))
            verify(MotorFoco.mover(Entrada.Cima)); compare(MotorFoco.atual, a(8))
            a(4).cima = null
        }

        function test_escopo() {
            MotorFoco.escopo = dialogo
            compare(MotorFoco.atual, d0)
            verify(MotorFoco.mover(Entrada.Direita)); compare(MotorFoco.atual, d1)
            verify(!MotorFoco.mover(Entrada.Cima)) // a grade fica fora do escopo
        }

        function test_tecladoEConfirmar() {
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy {}', raiz)
            spy.target = a(1); spy.signalName = "confirmado"
            keyClick(Qt.Key_Right)
            compare(MotorFoco.atual, a(1))
            keyClick(Qt.Key_Return)
            compare(spy.count, 1)
        }

        function test_mouse() {
            mouseMove(raiz, a(8).x + 50, a(8).y + 50)
            compare(MotorFoco.atual, a(8))
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy {}', raiz)
            spy.target = a(7); spy.signalName = "confirmado"
            mouseClick(raiz, a(7).x + 50, a(7).y + 50)
            compare(MotorFoco.atual, a(7))
            compare(spy.count, 1)
        }
    }
}
