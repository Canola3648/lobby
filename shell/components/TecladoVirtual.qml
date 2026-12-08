// Teclado virtual (mockup Teclado.dc.html): faixa de texto em cima e as
// teclas embaixo. B apaga, Y espaço, + OK, X cancela, L/R movem o cursor,
// LS alterna maiúscula. O teclado físico também digita aqui.
import QtQuick
import Lobby.Shell

Item {
    id: teclado
    objectName: "tecladoVirtual"
    anchors.fill: parent

    property var campo: Teclado.campo
    // Cópia do texto do campo: só volta para ele no OK.
    property string texto: ""
    property int cursor: 0
    property bool maiuscula: false
    property string layout: "abc"
    property string aviso: ""
    readonly property int maximo: campo ? campo.maximo : 32
    readonly property bool senha: campo ? campo.senha : false

    readonly property string linha1: "1234567890="
    readonly property string linha4: "zxcvbnm,.-+"
    readonly property var layouts: ({
        abc: [linha1, "qwertyuiop°", "asdfghjklçª", linha4],
        sym: [linha1, "@#$%&*()_/\\", "\"';:!?[]{}|", "~^`<>€£¥§•…"],
        acc: [linha1, "àáâãäåèéêëì", "íîïòóôõöùúû", linha4],
        ext: [linha1, "ñńņňçćčšśžź", "ýÿłđßæœøþðü", linha4]
    })

    property QtObject escopoAnterior: null
    property AreaFocavel selecaoAnterior: null

    Component.onCompleted: {
        texto = campo ? campo.texto : ""
        cursor = texto.length
        escopoAnterior = MotorFoco.escopo
        selecaoAnterior = MotorFoco.atual
        MotorFoco.escopo = painel
        Qt.callLater(() => MotorFoco.selecionar(teclaInicial))
        capturaTeclas.forceActiveFocus()
    }
    Component.onDestruction: {
        MotorFoco.escopo = escopoAnterior
        if (selecaoAnterior) MotorFoco.selecionar(selecaoAnterior)
    }

    function inserir(ch) {
        if (texto.length >= maximo) { aviso = "Limite de " + maximo + " caracteres."; return }
        texto = texto.slice(0, cursor) + ch + texto.slice(cursor)
        cursor += ch.length
        maiuscula = false
        aviso = ""
    }
    function apagar() {
        if (cursor === 0) return
        texto = texto.slice(0, cursor - 1) + texto.slice(cursor)
        cursor -= 1
        aviso = ""
    }
    function confirmar() {
        if (campo) campo.aplicar(texto)
        Teclado.fechar()
    }
    function cancelar() { Teclado.fechar() }

    Connections {
        target: Entrada
        function onAcionada(acao) {
            switch (acao) {
            case Entrada.Voltar: teclado.apagar(); break
            case Entrada.AcaoY: teclado.inserir(" "); break
            case Entrada.Mais: teclado.confirmar(); break
            case Entrada.AcaoX: teclado.cancelar(); break
            case Entrada.L: teclado.cursor = Math.max(0, teclado.cursor - 1); break
            case Entrada.R: teclado.cursor = Math.min(teclado.texto.length, teclado.cursor + 1); break
            case Entrada.AnalogicoEsq: teclado.maiuscula = !teclado.maiuscula; break
            }
        }
    }

    // Teclado físico digitando direto no teclado virtual.
    Item {
        id: capturaTeclas
        focus: true
        Keys.onPressed: (e) => {
            if (e.key === Qt.Key_Backspace) { teclado.apagar(); e.accepted = true }
            else if (e.text.length === 1 && e.text >= " ") { teclado.inserir(e.text); e.accepted = true }
        }
    }

    // Faixa de cima: pergunta e texto
    Rectangle {
        width: parent.width; height: 300
        color: Qt.rgba(24 / 255, 24 / 255, 28 / 255, 0.92)
        Row {
            x: 64; y: 34
            spacing: 14
            Avatar { tamanho: 34; administrador: false; anchors.verticalCenter: parent.verticalCenter }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: teclado.campo ? teclado.campo.pergunta : ""
                color: Theme.texto
                font.pixelSize: 20
            }
        }
        Item {
            x: 380; y: 130; width: 520
            Row {
                id: linhaTexto
                objectName: "textoTeclado"
                property string valor: teclado.texto
                height: 62
                x: 4
                Text {
                    anchors.bottom: parent.bottom
                    text: (teclado.senha ? "•".repeat(teclado.texto.length) : teclado.texto).slice(0, teclado.cursor)
                    color: Theme.texto
                    font { pixelSize: 44; weight: Font.Medium }
                }
                Rectangle { anchors.bottom: parent.bottom; anchors.bottomMargin: 6; width: 3; height: 46; color: Theme.destaque }
                Text {
                    anchors.bottom: parent.bottom
                    text: (teclado.senha ? "•".repeat(teclado.texto.length) : teclado.texto).slice(teclado.cursor)
                    color: Theme.texto
                    font { pixelSize: 44; weight: Font.Medium }
                }
            }
            Rectangle { y: 68; width: parent.width; height: 3; color: Theme.texto }
            Text {
                y: 79; width: parent.width
                horizontalAlignment: Text.AlignRight
                text: teclado.texto.length + "/" + teclado.maximo
                color: "#C9C9D0"
                font.pixelSize: 17
            }
            Text {
                y: 104
                text: teclado.aviso
                color: Theme.destaque
                font.pixelSize: 15
            }
        }
    }

    // Teclas
    Rectangle {
        id: painel
        y: 300; width: parent.width; height: parent.height - 300
        color: Qt.rgba(94 / 255, 94 / 255, 100 / 255, 0.97)
        TapHandler {} // não deixa o clique atravessar

        component Tecla: AreaFocavel {
            id: tecla
            property int coluna: 1
            property int linha: 1
            property int largura: 1
            property int altura: 1
            property string rotulo: ""
            property color fundo: "#6A6A70"
            property color corRotulo: "white"
            property int tamanhoRotulo: 20
            property string atalho: "" // glifo no canto (B, Y, +)
            property bool sublinhado: false
            x: 114 + (coluna - 1) * 84
            y: 14 + (linha - 1) * 68
            width: coluna + largura - 1 === 12 ? 128 : largura * 80 + (largura - 1) * 4
            height: altura * 64 + (altura - 1) * 4
            Rectangle {
                anchors.fill: parent
                color: tecla.fundo
                border { color: tecla.selecionado ? Theme.destaque : "transparent"; width: 4 }
            }
            Text {
                anchors.centerIn: parent
                text: tecla.rotulo
                color: tecla.corRotulo
                font.pixelSize: tecla.tamanhoRotulo
            }
            Rectangle {
                visible: tecla.sublinhado
                anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: 14 }
                width: 44; height: 3; color: Theme.destaque
            }
            Glifo {
                visible: tecla.atalho !== ""
                botao: tecla.atalho
                tamanho: 20
                color: Theme.fundo
                corTexto: Theme.texto
                anchors { right: parent.right; top: parent.top; margins: 6 }
            }
        }

        Repeater {
            model: 4
            Repeater {
                id: linhaTeclas
                required property int index
                readonly property int numeroLinha: index
                model: teclado.layouts[teclado.layout][numeroLinha].length
                Tecla {
                    id: teclaCaractere
                    required property int index
                    readonly property string caractere: teclado.layouts[teclado.layout][linhaTeclas.numeroLinha][index]
                    objectName: "tecla_" + linhaTeclas.numeroLinha + "_" + index
                    coluna: index + 1
                    linha: linhaTeclas.numeroLinha + 1
                    rotulo: teclado.maiuscula ? caractere.toUpperCase() : caractere
                    fundo: "#77777D"
                    tamanhoRotulo: 30
                    onConfirmado: teclado.inserir(rotulo)
                    Component.onCompleted: if (linhaTeclas.numeroLinha === 2 && index === 0) teclado.teclaInicial = teclaCaractere
                }
            }
        }
        Tecla { coluna: 1; linha: 5; rotulo: "PT"; onConfirmado: teclado.aviso = "Idioma do teclado: Português (Brasil)" }
        Tecla {
            coluna: 2; linha: 5; rotulo: "⇧"; tamanhoRotulo: 28
            corRotulo: teclado.maiuscula ? Theme.destaque : "white"
            onConfirmado: teclado.maiuscula = !teclado.maiuscula
        }
        Repeater {
            model: [["abc", "ABC"], ["sym", "#+="], ["acc", "ÀÁÂ"], ["ext", "ÑŃŅ"]]
            Tecla {
                required property var modelData
                required property int index
                coluna: 3 + index; linha: 5
                rotulo: modelData[1]; tamanhoRotulo: 19
                corRotulo: teclado.layout === modelData[0] ? Theme.destaque : "white"
                sublinhado: teclado.layout === modelData[0]
                onConfirmado: teclado.layout = modelData[0]
            }
        }
        Tecla {
            objectName: "teclaEspaco"
            coluna: 7; linha: 5; largura: 5
            rotulo: "Espaço"; fundo: "#8A8A90"; tamanhoRotulo: 21; atalho: "Y"
            onConfirmado: teclado.inserir(" ")
        }
        Tecla {
            objectName: "teclaApagar"
            coluna: 12; linha: 1
            rotulo: "⌫"; fundo: Theme.texto; corRotulo: "#3A3A40"; tamanhoRotulo: 30; atalho: "B"
            onConfirmado: teclado.apagar()
        }
        Tecla {
            coluna: 12; linha: 2; altura: 2
            rotulo: "Enter"; corRotulo: "#9A9AA0"
            onConfirmado: teclado.aviso = "Este campo tem uma linha só."
        }
        Tecla {
            objectName: "teclaOk"
            coluna: 12; linha: 4; altura: 2
            rotulo: "OK"; fundo: Theme.destaque; corRotulo: "#1E1E22"; tamanhoRotulo: 24; atalho: "+"
            onConfirmado: teclado.confirmar()
        }

        // Rodapé do teclado
        Item {
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom; leftMargin: 40; rightMargin: 40 }
            height: 58
            Row {
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                spacing: 26
                component Dica: Row {
                    property string botao
                    property string texto
                    property var acao: null
                    spacing: 8
                    Glifo { botao: parent.botao; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: parent.texto; color: Theme.texto; font.pixelSize: 18; anchors.verticalCenter: parent.verticalCenter }
                    TapHandler { onTapped: if (parent.acao) parent.acao() }
                }
                Dica { botao: "L"; texto: "←"; acao: () => teclado.cursor = Math.max(0, teclado.cursor - 1) }
                Dica { botao: "R"; texto: "→"; acao: () => teclado.cursor = Math.min(teclado.texto.length, teclado.cursor + 1) }
                Dica { botao: "LS"; texto: "Maiúscula"; acao: () => teclado.maiuscula = !teclado.maiuscula }
                Dica { botao: "X"; texto: "Cancelar"; acao: () => teclado.cancelar() }
                Dica { botao: "A"; texto: "Selecionar" }
            }
        }
    }

    property AreaFocavel teclaInicial: null
}
