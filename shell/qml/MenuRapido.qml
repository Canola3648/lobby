// Menu rápido: aparece ao segurar o Home, em qualquer tela (também por cima
// do jogo). Hora e bateria no topo; modo repouso, brilho, volume, perfil
// de desempenho (quando o sistema tem) e modo avião. B, Home ou clicar fora fecha (o Home é tratado no Main).
import QtQuick
import Lobby.Shell

Item {
    id: menu
    objectName: "menuRapido"
    anchors.fill: parent

    signal fechar()
    signal modoRepouso()

    readonly property bool aviao: Configuracoes.valor("aviao", Configuracoes.revisao)

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null
    Component.onCompleted: {
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = painel
        Qt.callLater(() => { if (MotorFoco.escopo === painel) MotorFoco.selecionar(linhaRepouso) })
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }
    Connections {
        target: Entrada
        enabled: !Entrada.cartaoAberto && !Teclado.aberto
        function onAcionada(acao) {
            if (acao === Entrada.Voltar) menu.fechar()  // o Home fica com o Main
        }
    }

    // Véu: clicar fora fecha.
    Rectangle {
        anchors.fill: parent
        color: Theme.veu
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: menu.fechar() }
    }

    Rectangle {
        id: painel
        objectName: "painelMenuRapido"
        width: 440; height: parent.height
        color: Theme.painel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) menu.fechar() } }
        NumberAnimation on x { from: -440; to: 0; duration: 140; easing.type: Easing.OutCubic }

        Column {
            id: topo
            x: 32; y: 32
            width: parent.width - 64
            spacing: 4
            Text {
                objectName: "horaMenuRapido"
                text: EstadoSistema.hora
                color: Theme.texto
                font { pixelSize: 44; weight: Font.Light }
            }
            Text {
                text: EstadoSistema.bateriaPresente
                      ? "Bateria " + EstadoSistema.bateria + "%" + (EstadoSistema.carregando ? " · carregando" : "")
                      : "Ligado na tomada"
                color: Theme.textoSuave
                font.pixelSize: 16
            }
        }
        Rectangle { x: 32; y: topo.y + topo.height + 20; width: parent.width - 64; height: 1; color: Theme.linha }

        Column {
            x: 16; y: topo.y + topo.height + 36
            width: parent.width - 32
            LinhaConfiguracao {
                id: linhaRepouso
                objectName: "rapido_repouso"
                rotulo: "Modo repouso"
                onConfirmado: menu.modoRepouso()
            }
            LinhaDeslizante {
                objectName: "rapido_brilho"
                rotulo: "Brilho da tela"
                larguraTrilho: 180
                valor: Brilho.valor
                onMudar: (v) => Brilho.definir(v)
            }
            LinhaDeslizante {
                objectName: "rapido_volume"
                visible: Audio.disponivel
                rotulo: "Volume"
                larguraTrilho: 180
                valor: Audio.volume
                onMudar: (v) => Audio.definirVolume(v)
            }
            // Perfil de energia (power-profiles-daemon): A passa para o próximo.
            LinhaConfiguracao {
                objectName: "rapido_desempenho"
                visible: Desempenho.disponivel
                habilitado: Desempenho.disponivel
                rotulo: "Desempenho"
                valor: Desempenho.nomePerfil
                onConfirmado: Desempenho.proximo()
            }
            LinhaConfiguracao {
                objectName: "rapido_aviao"
                rotulo: "Modo avião"
                valor: menu.aviao ? "Sim" : "Não"
                onConfirmado: {
                    const ligar = !menu.aviao
                    Configuracoes.definir("aviao", ligar)
                    Redes.ligarWifi(!ligar)
                    Bluetooth.ligar(!ligar)
                }
            }
        }

        Rodape {
            dicas: [{ botao: "B", texto: "Fechar" }, { botao: "A", texto: "OK" }]
        }
    }
}
