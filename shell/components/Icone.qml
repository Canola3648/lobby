// Ícone monocromático do Lobby (SVG claro). No tema claro é tingido com a cor
// do texto, para continuar visível sobre o fundo claro.
import QtQuick
import QtQuick.Effects
import Lobby.Shell

Image {
    id: icone
    property color cor: Theme.texto
    layer.enabled: Theme.claro
    layer.effect: MultiEffect {
        colorization: 1.0
        colorizationColor: icone.cor
        brightness: -0.6
    }
}
