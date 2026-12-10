// Glifo de botão (A, B, X, Y, +...) no formato do dispositivo em uso.
import QtQuick
import Lobby.Shell

Rectangle {
    id: glyph
    // Chave abstrata do mockup: A (confirmar), B (voltar), X, Y, +, L, R.
    property string btn: "A"
    property int size: 22
    property color textColor: Theme.background
    readonly property string caption: Input.glyphs[btn] ?? btn
    readonly property bool wide: caption.length > 1

    height: size
    radius: size / 2
    width: Math.max(size, label.implicitWidth + (wide ? size * 0.64 : 0))
    color: Theme.text

    Text {
        id: label
        anchors.centerIn: parent
        text: glyph.caption
        color: glyph.textColor
        font { pixelSize: Math.round(glyph.size * (glyph.wide ? 0.5 : 0.58)); weight: Font.Bold }
    }
}
