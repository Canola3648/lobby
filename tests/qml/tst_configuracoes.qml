// Configurações: menu de seções, entrar e sair das linhas, sim/não, painel de
// escolha, diálogo, subtela, tema e voltar para a Home.
import QtQuick
import QtTest
import Lobby.Shell

Item {
    id: raiz
    width: 1280; height: 720
    Rectangle { anchors.fill: parent; color: Theme.fundo }

    Component {
        id: componenteTela
        TelaConfiguracoes {}
    }

    TestCase {
        name: "Configuracoes"
        when: windowShown

        function init() { Configuracoes.restaurarPadroes() }

        function criar() {
            const t = createTemporaryObject(componenteTela, raiz)
            verify(t)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "secao_assistencia")
            return t
        }
        function irParaSecao(t, id) {
            for (let i = 0; i < 20 && MotorFoco.atual.objectName !== "secao_" + id; ++i)
                Entrada.acionar(Entrada.Baixo)
            compare(MotorFoco.atual.objectName, "secao_" + id)
            tryVerify(() => t.secaoId === id)
        }
        function capturar(t, nome) {
            if (pastaCapturas) grabImage(raiz).save(pastaCapturas + "/" + nome + ".png")
        }

        function test_menuMostraSecaoEVoltar() {
            const t = criar()
            const spy = createTemporaryQmlObject('import QtTest; SignalSpy { signalName: "voltar" }', raiz)
            spy.target = t
            Entrada.acionar(Entrada.Baixo)
            compare(t.secaoId, "aviao")
            Entrada.acionar(Entrada.Cima)
            compare(t.secaoId, "assistencia")
            // Direita entra nas linhas; Esquerda volta ao menu.
            Entrada.acionar(Entrada.Direita)
            verify(t.naLista)
            compare(MotorFoco.atual.objectName, "linha_saude")
            Entrada.acionar(Entrada.Baixo)
            compare(MotorFoco.atual.objectName, "linha_erros")
            Entrada.acionar(Entrada.Baixo) // última linha: não sai da lista
            compare(MotorFoco.atual.objectName, "linha_erros")
            Entrada.acionar(Entrada.Esquerda)
            verify(!t.naLista)
            compare(MotorFoco.atual.objectName, "secao_assistencia")
            // B nas linhas volta ao menu; B no menu sai.
            Entrada.acionar(Entrada.Confirmar)
            verify(t.naLista)
            Entrada.acionar(Entrada.Voltar)
            verify(!t.naLista)
            compare(spy.count, 0)
            Entrada.acionar(Entrada.Voltar)
            compare(spy.count, 1)
        }

        function test_simNao() {
            const t = criar()
            irParaSecao(t, "bloqueio")
            Entrada.acionar(Entrada.Direita)
            const linha = MotorFoco.atual
            compare(linha.objectName, "linha_bloqueioRepouso")
            compare(linha.valor, "Sim")
            Entrada.acionar(Entrada.Confirmar)
            compare(linha.valor, "Não")
            verify(!Configuracoes.bloquearNoRepouso)
            Entrada.acionar(Entrada.Confirmar)
            verify(Configuracoes.bloquearNoRepouso)
        }

        function test_painelDeEscolha() {
            const t = criar()
            irParaSecao(t, "repouso")
            Entrada.acionar(Entrada.Direita)
            const linha = MotorFoco.atual
            compare(linha.objectName, "linha_repousoAutomatico")
            compare(linha.valor, "10 minutos")
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "painelEscolha") !== null)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_3")
            capturar(t, "painel")
            // B fecha sem mudar e devolve a seleção.
            Entrada.acionar(Entrada.Voltar)
            tryVerify(() => findChild(t, "painelEscolha") === null)
            compare(MotorFoco.atual, linha)
            verify(t.naLista)
            // Escolher "30 minutos".
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_3")
            Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "painelEscolha") === null)
            compare(Configuracoes.repousoAutomatico, 30)
            compare(linha.valor, "30 minutos")
            compare(MotorFoco.atual, linha)
        }

        function test_dialogoRestaurar() {
            Configuracoes.definir("tema", "claro")
            const t = criar()
            irParaSecao(t, "sistema")
            capturar(t, "sistema")
            Entrada.acionar(Entrada.Direita)
            while (MotorFoco.atual.objectName !== "linha_restaurar") Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "dialogoConfirmacao") !== null)
            // Começa no Cancelar.
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "botaoCancelar")
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "dialogoConfirmacao") === null)
            verify(Configuracoes.temaClaro)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "botaoCancelar")
            Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual.objectName, "botaoOk")
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "dialogoConfirmacao") === null)
            verify(!Configuracoes.temaClaro)
            compare(MotorFoco.atual.objectName, "linha_restaurar")
        }

        function test_temaClaro() {
            const t = criar()
            irParaSecao(t, "temas")
            Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual.objectName, "tema_claro")
            Entrada.acionar(Entrada.Confirmar)
            verify(Theme.claro)
            compare(MotorFoco.atual.valor, "Ativo")
            capturar(t, "tema-claro")
            Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Confirmar)
            verify(!Theme.claro)
        }

        function test_subtelaVoltaParaLinha() {
            const t = criar()
            irParaSecao(t, "controles")
            Entrada.acionar(Entrada.Direita)
            while (MotorFoco.atual.objectName !== "linha_avancado") Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "subtela") !== null)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "linha_layout")
            compare(MotorFoco.atual.valor, "Automático")
            // Escolher "Botão da direita" dentro da subtela.
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "painelEscolha") !== null)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "opcao_0")
            Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "painelEscolha") === null)
            compare(Configuracoes.valor("controles/layout"), 2)
            // B do painel não fecha a subtela; o B seguinte sim.
            compare(MotorFoco.atual.objectName, "linha_layout")
            capturar(t, "subtela")
            Entrada.acionar(Entrada.Voltar)
            tryVerify(() => findChild(t, "subtela") === null)
            compare(MotorFoco.atual.objectName, "linha_avancado")
            verify(t.naLista)
        }

        function test_gerenciarDados() {
            const t = criar()
            irParaSecao(t, "dados")
            tryVerify(() => Armazenamento.discos.length >= 1)
            compare(Armazenamento.discos[0].nome, "Disco do sistema")
            verify(Armazenamento.discos[0].livre.endsWith("B"))
            compare(Armazenamento.pastas.length, 3)
            tryVerify(() => Armazenamento.pastas[0].tamanho !== "…", 5000)
            capturar(t, "dados")
        }

        function test_internet() {
            const t = criar()
            irParaSecao(t, "internet")
            const info = findChild(t, "info_conexao")
            verify(info)
            verify(["Conexão por cabo", "Conexão por rede Wi-Fi", "Sem conexão"].indexOf(info.valor) >= 0)
            capturar(t, "internet")
            // Testar conexão (valores falsos, sem rede): indicador, depois a tabela cheia.
            Entrada.acionar(Entrada.Direita)
            Entrada.acionar(Entrada.Baixo)
            compare(MotorFoco.atual.objectName, "linha_testar")
            Entrada.acionar(Entrada.Confirmar)
            tryCompare(t, "totalSubtelas", 1)
            verify(TesteConexao.rodando)
            const estado = findChild(t, "estadoTeste")
            compare(estado.text, "Testando a conexão...\nAguarde.")
            tryVerify(() => TesteConexao.concluido, 3000)
            compare(estado.text, "O teste de conexão foi concluído.")
            compare(findChild(t, "teste_3").valor, "Normal")
            compare(findChild(t, "teste_4").valor, "20,5 Mbps")
            capturar(t, "internet-teste")
            Entrada.acionar(Entrada.Voltar)
            tryCompare(t, "totalSubtelas", 0)
            // Configurações de internet: a linha do cabo está sempre lá.
            Entrada.acionar(Entrada.Cima)
            Entrada.acionar(Entrada.Confirmar)
            tryCompare(t, "totalSubtelas", 1)
            verify(findChild(t, "rede_cabo"))
            capturar(t, "internet-redes")
        }

        function test_avatar() {
            const corAntes = String(Usuario.corIcone)
            const t = criar()
            irParaSecao(t, "avatar")
            Entrada.acionar(Entrada.Direita)
            compare(MotorFoco.atual.objectName, "linha_corIcone")
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "painelEscolha") !== null)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName.startsWith("opcao_"))
            const antes = parseInt(MotorFoco.atual.objectName.slice(6))
            Entrada.acionar(antes === 0 ? Entrada.Baixo : Entrada.Cima)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "painelEscolha") === null)
            verify(!Qt.colorEqual(Usuario.corIcone, corAntes))
            Usuario.corIcone = corAntes
        }

        function test_dataEHoraManual() {
            const t = criar()
            irParaSecao(t, "sistema")
            Entrada.acionar(Entrada.Direita)
            while (MotorFoco.atual.objectName !== "linha_dataHora") Entrada.acionar(Entrada.Baixo)
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "subtela") !== null)
            tryVerify(() => MotorFoco.atual && MotorFoco.atual.objectName === "linha_horaAutomatica")
            capturar(t, "data-hora")
            Entrada.acionar(Entrada.Voltar)
            tryVerify(() => findChild(t, "subtela") === null)
            compare(MotorFoco.atual.objectName, "linha_dataHora")
        }

        function test_novoUsuarioValida() {
            const t = criar()
            irParaSecao(t, "usuarios")
            Entrada.acionar(Entrada.Direita)
            while (MotorFoco.atual.objectName !== "linha_adicionarUsuario") Entrada.acionar(Entrada.Baixo)
            if (!Usuarios.disponivel) return
            Entrada.acionar(Entrada.Confirmar)
            tryVerify(() => findChild(t, "subtela") !== null)
            capturar(t, "novo-usuario")
            Entrada.acionar(Entrada.Voltar)
            tryVerify(() => findChild(t, "subtela") === null)
        }

        function test_linhaDeslizante() {
            const t = createTemporaryQmlObject('import QtQuick; import Lobby.Shell; Column { width: 600; LinhaDeslizante { property int ultimo: -1; valor: 50; onMudar: (v) => { ultimo = v; valor = v } } }', raiz)
            const l = t.children[0]
            MotorFoco.escopo = t
            MotorFoco.selecionar(l)
            Entrada.acionar(Entrada.Direita)
            compare(l.valor, 55)
            Entrada.acionar(Entrada.Esquerda)
            Entrada.acionar(Entrada.Esquerda)
            compare(l.valor, 45)
            compare(MotorFoco.atual, l) // não saiu da linha
        }
    }
}
