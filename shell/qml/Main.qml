// Janela principal do shell. O conteúdo é desenhado em 1280×720 (resolução
// do mockup) e escalado para a tela, mantendo a proporção.
import QtQuick
import QtQuick.Window

Window {
    id: janela
    objectName: "janelaPrincipal"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia
    visible: true
    title: "Aspis"
    color: Theme.fundo

    // Tela atual: primeiroBoot, bloqueio, repouso, home, provisoria ou teste. "--tela=home" pula o bloqueio.
    // Decidida uma vez só, na abertura: não pode ser binding, senão marcar o
    // primeiro boot como concluído trocaria a tela para o bloqueio no meio do
    // "Começar", em vez de ir para a Home.
    property string tela: ""
    function telaInicial() {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--tela=")) return arg.slice(7)
        return Usuario.primeiroBootConcluido ? "bloqueio" : "primeiroBoot"
    }
    Component.onCompleted: {
        if (tela === "") tela = telaInicial()
        // O BlueZ religa o adaptador no boot; o modo avião manda.
        if (Configuracoes.valor("aviao")) Bluetooth.ligar(false)
    }
    property string tituloProvisorio: ""
    property bool energiaAberta: false
    // Onde a seleção estava na Home, para voltar ao mesmo lugar.
    property string selecaoHome: ""
    property string tileHome: ""

    // A troca acontece depois que a ação atual termina de ser distribuída;
    // senão a tela nova recebe o mesmo botão (ex.: o A que desbloqueou
    // confirmaria o atalho restaurado na Home).
    function irPara(nome) {
        energiaAberta = false
        Qt.callLater(() => { janela.tela = nome })
    }

    // Modo repouso automático: depois do tempo escolhido em Configurações >
    // Modo repouso (padrão 10 min), a tela apaga. Ao acordar com o Home, vai
    // para o bloqueio (ou direto para a Home, se "Bloquear no modo repouso"
    // estiver desligado). Assim, depois de desbloquear, o bloqueio só volta
    // por Energia > Modo repouso ou por inatividade.
    // "--repouso-apos=<segundos>" muda o tempo (0 desliga), para testes.
    property int segundosAteRepouso: {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--repouso-apos=")) return parseInt(arg.slice(15))
        return Configuracoes.repousoAutomatico * 60
    }
    Timer {
        id: inatividade
        interval: Math.max(1, janela.segundosAteRepouso) * 1000
        running: janela.segundosAteRepouso > 0 && janela.tela !== "repouso" && janela.tela !== "primeiroBoot"
                 && janela.tela !== ""
        onTriggered: janela.irPara("repouso")
    }

    // Botão Home de qualquer tela desbloqueada volta para a Home.
    Connections {
        target: Entrada
        function onAcionada(acao) {
            if (acao === Entrada.Home && !Teclado.aberto && !AgentePolkit.pedindo && janela.tela !== "bloqueio"
                    && janela.tela !== "repouso" && janela.tela !== "primeiroBoot")
                janela.irPara("home")
        }
        function onAtividade() { if (inatividade.running) inatividade.restart() }
    }

    // Saída de emergência durante o desenvolvimento.
    Shortcut { sequence: "Ctrl+Alt+Backspace"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }

    Item {
        id: palco
        objectName: "palco"
        width: Theme.larguraReferencia
        height: Theme.alturaReferencia
        anchors.centerIn: parent
        scale: Math.min(janela.width / width, janela.height / height)

        Loader {
            id: carregador
            objectName: "carregador"
            anchors.fill: parent
            sourceComponent: ({
                primeiroBoot: telaPrimeiroBoot, bloqueio: telaBloqueio, repouso: telaRepouso, home: telaHome, provisoria: telaProvisoria, teste: telaTeste,
                configuracoes: telaConfiguracoes
            })[janela.tela] ?? telaHome
        }

        // Pedido de senha do polkit, por cima de tudo (menos do teclado).
        Loader {
            anchors.fill: parent
            active: AgentePolkit.pedindo
            z: 9
            sourceComponent: CartaoSenha {}
        }

        Loader {
            anchors.fill: parent
            active: Teclado.aberto
            z: 10
            sourceComponent: TecladoVirtual {}
        }

        Loader {
            anchors.fill: parent
            active: janela.energiaAberta
            sourceComponent: DialogoEnergia {
                onFechar: janela.energiaAberta = false
                onModoRepouso: janela.irPara("repouso")
            }
        }
    }

    Component {
        id: telaBloqueio
        TelaBloqueio {
            onDesbloqueado: janela.irPara("home")
            onAbrirDestaque: { janela.tituloProvisorio = "Novidades"; janela.irPara("provisoria") }
        }
    }
    Component {
        id: telaPrimeiroBoot
        TelaPrimeiroBoot { onConcluido: janela.irPara("home") }
    }
    Component {
        id: telaRepouso
        TelaRepouso { onAcordar: janela.irPara(Configuracoes.bloquearNoRepouso ? "bloqueio" : "home") }
    }
    Component {
        id: telaHome
        TelaHome {
            ativa: !janela.energiaAberta
            selecaoInicial: janela.selecaoHome
            selecaoTile: janela.tileHome
            onSelecaoMudou: (nome) => {
                janela.selecaoHome = nome
                if (nome.startsWith("tile")) janela.tileHome = nome
            }
            onAbrirAtalho: (id, nome) => {
                if (id === "energia") { janela.energiaAberta = true; return }
                if (id === "configuracoes") { janela.irPara("configuracoes"); return }
                janela.tituloProvisorio = nome
                janela.irPara("provisoria")
            }
            onAbrirUsuario: { janela.tituloProvisorio = "Página do usuário"; janela.irPara("provisoria") }
        }
    }
    Component {
        id: telaProvisoria
        TelaProvisoria {
            titulo: janela.tituloProvisorio
            onVoltar: janela.irPara("home")
        }
    }
    Component { id: telaTeste; TelaTeste {} }
    Component {
        id: telaConfiguracoes
        TelaConfiguracoes {
            onVoltar: janela.irPara("home")
            onTestarEntrada: janela.irPara("teste")
        }
    }

    // Posição do botão de confirmar forçada em Configurações > Controles.
    Binding {
        target: Entrada
        property: "layoutForcado"
        value: Configuracoes.valor("controles/layout", Configuracoes.revisao)
    }
}
