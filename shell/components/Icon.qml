// Monochrome Lobby icon (light SVG). In the light theme it is tinted with the
// text color, to stay visible on the light background.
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
