// Campo de texto navegável. Com controle conectado, A abre o teclado
// virtual; sem controle, digita direto no teclado físico (Enter/Esc saem).
import QtQuick
import Aspis.Shell

AreaFocavel {
    id: campo
    property string rotulo: ""
    property string texto: ""
    property bool senha: false
    property int maximo: 32
    property string placeholder: ""
    // Frase no topo do teclado virtual.
    property string pergunta: senha ? "Insira a senha." : "Insira o texto."
    property int tamanhoFonte: 18
    readonly property bool editando: entrada.activeFocus

    signal editado()

    implicitWidth: 300
    implicitHeight: (rotulo ? legenda.height + 6 : 0) + caixa.height

    function aplicar(novo) { texto = novo; editado() }

    onConfirmado: {
        if (Entrada.controleConectado) Teclado.abrir(campo)
        else entrada.forceActiveFocus()
    }

    Text {
        id: legenda
        visible: campo.rotulo !== ""
        text: campo.rotulo
        color: Theme.textoSecundario
        font.pixelSize: 13
    }
    Rectangle {
        id: caixa
        y: campo.rotulo ? legenda.height + 6 : 0
        width: parent.width
        height: campo.tamanhoFonte + 30
        color: Theme.painel
        border { color: campo.selecionado || campo.editando ? Theme.destaque : Theme.textoDesativado; width: campo.selecionado ? 3 : 2 }

        TextInput {
            id: entrada
            anchors { fill: parent; leftMargin: 14; rightMargin: 14 }
            verticalAlignment: TextInput.AlignVCenter
            text: campo.texto
            color: Theme.texto
            font.pixelSize: campo.tamanhoFonte
            echoMode: campo.senha ? TextInput.Password : TextInput.Normal
            passwordCharacter: "•"
            maximumLength: campo.maximo
            clip: true
            activeFocusOnPress: false
            onTextEdited: { campo.texto = text; campo.editado() }
            Keys.onPressed: (e) => {
                if (e.key === Qt.Key_Return || e.key === Qt.Key_Enter || e.key === Qt.Key_Escape || e.key === Qt.Key_Tab) {
                    entrada.focus = false
                    e.accepted = true
                    if (e.key === Qt.Key_Tab) MotorFoco.mover(Entrada.Baixo)
                } else if (e.key === Qt.Key_Up || e.key === Qt.Key_Down) {
                    entrada.focus = false
                    MotorFoco.mover(e.key === Qt.Key_Up ? Entrada.Cima : Entrada.Baixo)
                    e.accepted = true
                }
            }
        }
        Text {
            anchors { left: parent.left; leftMargin: 14; verticalCenter: parent.verticalCenter }
            visible: campo.texto === "" && !campo.editando
            text: campo.placeholder
            color: Theme.textoDesativado
            font.pixelSize: campo.tamanhoFonte
        }
    }
    // Sair do campo quando a seleção vai para outro item.
    onSelecionadoChanged: if (!selecionado) entrada.focus = false
}
