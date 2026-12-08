import QtQuick
import Aspis.Shell

Column {
    property var tela
    LinhaDeslizante {
        objectName: "linha_brilho"
        visible: Brilho.disponivel
        rotulo: "Brilho"
        valor: Brilho.valor
        nota: "Use os direcionais para a esquerda e para a direita para ajustar."
        onMudar: (v) => Brilho.definir(v)
    }
    Mensagem {
        visible: !Brilho.disponivel
        texto: "O brilho desta tela não pode ser ajustado pelo sistema. Use os botões do próprio monitor."
    }
}
