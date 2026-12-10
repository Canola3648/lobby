// Ícone monocromático do Lobby (SVG claro). No tema claro é tingido com a cor
// do texto, para continuar visível sobre o fundo claro.
import QtQuick
import QtQuick.Effects
import Lobby.Shell

Image {
    id: icon
    property color colorValue: Theme.text
    layer.enabled: Theme.isLight
    layer.effect: MultiEffect {
        colorization: 1.0
        colorizationColor: icon.colorValue
        brightness: -0.6
    }
}
