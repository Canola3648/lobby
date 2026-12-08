// Teclado virtual: abre com controle, digita, apaga, espaço, OK e cancelar.
import QtQuick
import QtTest
import Aspis.Shell

Item {
    id: raiz
    width: 1280; height: 720

    CampoTexto { id: campo; x: 100; y: 100; width: 300; texto: "Maou"; maximo: 6 }
    Loader { anchors.fill: parent; active: Teclado.aberto; sourceComponent: TecladoVirtual {} }

    TestCase {
        name: "TecladoVirtual"
        when: windowShown

        function init() {
            MotorFoco.escopo = null
            campo.texto = "Maou"
            Entrada.conectarControle(301, Entrada.Xbox)
            MotorFoco.selecionar(campo)
        }
        function cleanup() {
            Teclado.fechar()
            Entrada.desconectarControle(301)
        }
        function teclado() { return findChild(raiz, "tecladoVirtual") }

        function test_digitarEConfirmar() {
            Entrada.acionar(Entrada.Confirmar)
            verify(Teclado.aberto)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tecla_2_0") // "a"
            Entrada.acionar(Entrada.Confirmar)
            compare(teclado().texto, "Maoua")
            Entrada.acionar(Entrada.Voltar) // B apaga
            compare(teclado().texto, "Maou")
            Entrada.acionar(Entrada.AnalogicoEsq) // maiúscula
            Entrada.acionar(Entrada.Confirmar)
            compare(teclado().texto, "MaouA")
            Entrada.acionar(Entrada.AcaoY) // espaço
            Entrada.acionar(Entrada.AcaoY) // passou do limite
            compare(teclado().texto, "MaouA ")
            verify(teclado().aviso.indexOf("Limite") === 0)
            Entrada.acionar(Entrada.Mais) // OK
            verify(!Teclado.aberto)
            compare(campo.texto, "MaouA ")
            // A seleção volta para o campo.
            compare(MotorFoco.atual, campo)
        }

        function test_cursorECancelar() {
            Entrada.acionar(Entrada.Confirmar)
            Entrada.acionar(Entrada.L)
            Entrada.acionar(Entrada.L)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "tecla_2_0")
            Entrada.acionar(Entrada.Confirmar)
            compare(teclado().texto, "Maaou")
            Entrada.acionar(Entrada.AcaoX) // cancelar
            verify(!Teclado.aberto)
            compare(campo.texto, "Maou")
        }

        function test_semControleDigitaDireto() {
            Entrada.desconectarControle(301)
            Entrada.acionar(Entrada.Confirmar)
            verify(!Teclado.aberto)
            verify(campo.editando)
            keyClick(Qt.Key_X)
            compare(campo.texto, "Maoux")
            keyClick(Qt.Key_Return)
            verify(!campo.editando)
        }
    }
}
