// Linha com barra (volume, brilho): Esquerda/Direita mudam o valor em
// "passo"; o mouse clica ou arrasta na barra; a roda também ajusta.
import QtQuick
import Lobby.Shell

FocusableArea {
    id: row
    property string label: ""
    property string note: ""
    property int value: 0        // 0..100
    property int step: 5
    // Largura da barra; -1 = automática (até 300 px, sem cobrir o rótulo).
    property int trackWidth: -1
    signal change(int newOne)

    sideCapture: true
    width: parent ? parent.width : 600
    height: body.height + 26
    opacity: isEnabled ? 1 : 0.45
    onSide: (d) => row.change(Math.max(0, Math.min(100, row.value + d * row.step)))

    Rectangle {
        anchors.fill: parent
        color: row.selected ? Theme.selected : "transparent"
        border { color: row.selected ? Theme.accent : "transparent"; width: 3 }
    }
    Rectangle {
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
        height: 1; color: Theme.weakLine; visible: !row.selected
    }
    Column {
        id: body
        x: 16; width: parent.width - 32
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Item {
            width: parent.width; height: 28
            Text {
                id: labelText
                anchors.verticalCenter: parent.verticalCenter
                text: row.label
                color: Theme.text
                font.pixelSize: 17
            }
            Text {
                id: pct
                objectName: "value"
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                width: 48
                horizontalAlignment: Text.AlignRight
                text: row.value + "%"
                color: Theme.accent
                font.pixelSize: 15
            }
            Item {
                id: track
                anchors { right: pct.left; rightMargin: 16; verticalCenter: parent.verticalCenter }
                // Até 300 px, sem nunca passar por cima do rótulo (painéis estreitos).
                width: row.trackWidth > 0 ? row.trackWidth
                       : Math.max(80, Math.min(300, parent.width - labelText.implicitWidth - pct.width - 40))
                height: 28
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width; height: 6; radius: 3
                    color: Theme.line
                    Rectangle { width: parent.width * row.value / 100; height: parent.height; radius: 3; color: Theme.accent }
                }
                Rectangle {
                    x: track.width * row.value / 100 - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    width: 18; height: 18; radius: 9
                    color: Theme.text
                    border { color: Theme.accent; width: row.selected ? 3 : 0 }
                }
                MouseArea {
                    anchors.fill: parent
                    function apply(mx) { row.change(Math.round(Math.max(0, Math.min(1, mx / width)) * 100)) }
                    onPressed: (e) => apply(e.x)
                    onPositionChanged: (e) => { if (pressed) apply(e.x) }
                    onWheel: (e) => row.change(Math.max(0, Math.min(100, row.value + (e.angleDelta.y > 0 ? 1 : -1) * row.step)))
                }
            }
        }
        Text {
            width: parent.width
            visible: row.note !== ""
            text: row.note
            color: Theme.secondaryText
            font.pixelSize: 13
            wrapMode: Text.WordWrap
        }
    }
}
