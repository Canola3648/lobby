// Primeiro boot: passos, validação do perfil e conclusão.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: raiz
    width: 1280; height: 720

    Component { id: componente; TelaPrimeiroBoot {} }

    TestCase {
        name: "PrimeiroBoot"
        when: windowShown

        function criar(precisaAdmin) {
            Usuario.primeiroBootConcluido = false
            const t = createTemporaryObject(componente, raiz)
            if (precisaAdmin) t.inicioAdmin = false
            else t.inicioAdmin = true
            return t
        }

        function test_semPassoAdmin() {
            const t = criar(false)
            compare(t.atual, "boasvindas")
            Entrada.acionar(Entrada.Confirmar)
            compare(t.atual, "perfil")
            Entrada.acionar(Entrada.Voltar)
            compare(t.atual, "boasvindas")
            Entrada.acionar(Entrada.Confirmar)
            // Escolhe a 3ª cor e salva com +.
            tryVerify(() => MotorFoco.atual !== null)
            MotorFoco.selecionar(findChild(t, "cor2"))
            Entrada.acionar(Entrada.Confirmar)
            compare(t.cor, 2)
            Entrada.acionar(Entrada.Mais)
            compare(t.atual, "pronto")
            compare(String(Usuario.corIcone), "#7a44c9")
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "concluido" }', raiz)
            spy.target = t
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "botaoComecar")
            Entrada.acionar(Entrada.Confirmar)
            compare(spy.count, 1)
            verify(Usuario.primeiroBootConcluido)
        }

        function test_validacaoDoPerfil() {
            const t = criar(false)
            Entrada.acionar(Entrada.Confirmar)
            t.apelido = "  "
            Entrada.acionar(Entrada.Mais)
            compare(t.atual, "perfil")
            compare(t.erroPerfil, "Digite um apelido.")
            t.apelido = "Maou"
            t.trocarSenha = true
            findChild(t, "senhaNova").texto = "abc"
            Entrada.acionar(Entrada.Mais)
            compare(t.erroPerfil, "Digite a senha atual.")
            findChild(t, "senhaAtual").texto = "x"
            Entrada.acionar(Entrada.Mais)
            compare(t.erroPerfil, "A nova senha precisa ter pelo menos 4 caracteres.")
            findChild(t, "senhaNova").texto = "abcd"
            findChild(t, "senhaConfirma").texto = "abce"
            Entrada.acionar(Entrada.Mais)
            compare(t.erroPerfil, "As senhas novas não são iguais.")
        }

        function test_passoAdminPodeSerPulado() {
            const t = criar(true)
            Entrada.acionar(Entrada.Confirmar)
            compare(t.atual, "admin")
            // Sem escolher, A não avança (só seleciona/edita o campo).
            Entrada.acionar(Entrada.Mais)
            compare(t.atual, "admin")
            Entrada.acionar(Entrada.Confirmar) // tornar sem senha: pede a senha
            MotorFoco.selecionar(findChild(t, "botaoTornarAdmin"))
            Entrada.acionar(Entrada.Confirmar)
            compare(t.erroAdmin, "Digite a senha do root.")
            MotorFoco.selecionar(findChild(t, "botaoAgoraNao"))
            Entrada.acionar(Entrada.Confirmar)
            compare(t.estadoAdmin, "pulado")
            compare(t.atual, "admin")
            tryVerify(() => MotorFoco.atual === null)
            Entrada.acionar(Entrada.Confirmar)
            compare(t.atual, "perfil")
        }
    }
}
