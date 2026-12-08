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

    // Tela atual: bloqueio, home, provisoria ou teste. "--tela=home" pula o bloqueio.
    property string tela: {
        for (const arg of Qt.application.arguments)
            if (arg.startsWith("--tela=")) return arg.slice(7)
        return "bloqueio"
    }
    property string tituloProvisorio: ""
    property bool energiaAberta: false
    // Onde a seleção estava na Home, para voltar ao mesmo lugar.
    property string selecaoHome: ""
    property string tileHome: ""

    function irPara(nome) { energiaAberta = false; tela = nome }

    // Botão Home de qualquer tela desbloqueada volta para a Home.
    Connections {
        target: Entrada
        function onAcionada(acao) {
            if (acao === Entrada.Home && janela.tela !== "bloqueio") janela.irPara("home")
        }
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
                bloqueio: telaBloqueio, home: telaHome, provisoria: telaProvisoria, teste: telaTeste
            })[janela.tela] ?? telaHome
        }

        Loader {
            anchors.fill: parent
            active: janela.energiaAberta
            sourceComponent: DialogoEnergia {
                onFechar: janela.energiaAberta = false
                onModoRepouso: janela.irPara("bloqueio")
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
}
