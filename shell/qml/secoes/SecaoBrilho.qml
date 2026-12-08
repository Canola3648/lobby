import QtQuick
import Aspis.Shell

Column {
    property var tela
    LinhaDeslizante {
        objectName: "linha_brilho"
        rotulo: "Brilho"
        valor: Brilho.valor
        nota: Brilho.porSoftware
              ? "Este monitor não deixa o sistema mudar a luz dele: o Aspis escurece a imagem. Para mais brilho que isso, use os botões do monitor."
              : "Use os direcionais para a esquerda e para a direita para ajustar."
        onMudar: (v) => Brilho.definir(v)
    }
}
