import QtQuick
import Lobby.Shell

Column {
    property var view
    SliderRow {
        objectName: "row_brightness"
        label: "Brilho"
        value: Brightness.value
        note: Brightness.bySoftware
              ? "Este monitor não deixa o sistema mudar a luz dele: o Lobby escurece a imagem. Para mais brilho que isso, use os botões do monitor."
              : "Use os direcionais para a esquerda e para a direita para ajustar."
        onChange: (v) => Brightness.set(v)
    }
}
