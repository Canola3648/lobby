// Página que abre por cima das Configurações (mockup: "Configurações de
// amigos"): título e uma lista de 920 px centralizada. B volta para a linha
// de onde veio.
import QtQuick
import Lobby.Shell

Rectangle {
    id: subscreen
    objectName: "subscreen"
    anchors.fill: parent
    color: Theme.background

    property string title: ""
    property Component comp: null
    // A tela de Configurações, para escolher/confirmar/avisar.
    property var settings: null
    property int level: 0
    signal close()

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        Qt.callLater(() => { if (subscreen.isOpen) { FocusEngine.scope = content; FocusEngine.selectInitial() } })
    }
    property bool isOpen: true
    Component.onDestruction: {
        isOpen = false
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    readonly property bool covered: Input.cardOpen || settings && (settings.panel !== null || settings.dialog !== null
                                                      || level < settings.subscreenCount - 1)
    Connections {
        target: Input
        enabled: !subscreen.covered
        function onActionFired(action) {
            // O conteúdo pode tratar botões extras (ex.: Y = Atualizar): função acionar(acao).
            const item = loader.item
            if (item && typeof item.trigger === "function" && item.trigger(action)) return
            if (action === Input.Back) subscreen.close()
        }
    }
    Connections {
        target: FocusEngine
        enabled: !subscreen.covered
        function onCurrentChanged() {
            const a = FocusEngine.current
            if (!a) return
            for (let p = a; p; p = p.parent) {
                if (p === content) {
                    const y = a.mapToItem(content, 0, 0).y
                    if (y - 24 < flick.contentY) flick.contentY = Math.max(0, y - 24)
                    else if (y + a.height + 24 > flick.contentY + flick.height)
                        flick.contentY = Math.min(Math.max(0, flick.contentHeight - flick.height), y + a.height + 24 - flick.height)
                    return
                }
            }
        }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.NoButton }

    Item {
        x: 28; width: parent.width - 56; height: 72
        Text {
            x: 16; anchors.verticalCenter: parent.verticalCenter
            text: subscreen.title
            color: Theme.text
            font { pixelSize: 22; weight: Font.Medium }
        }
        Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
    }
    Flickable {
        id: flick
        y: 72; width: parent.width; height: parent.height - 72 - 64
        contentHeight: content.height + 42
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Behavior on contentY { NumberAnimation { duration: 120 } }
        Item {
            id: content
            objectName: "subscreenContent"
            x: (flick.width - width) / 2; y: 18
            width: 920
            height: loader.item ? loader.item.height : 0
            Loader {
                id: loader
                width: parent.width
                sourceComponent: subscreen.comp
                onLoaded: if (item.width !== undefined) item.width = Qt.binding(() => content.width)
            }
        }
    }
    // O conteúdo pode trocar as dicas do rodapé (propriedade "dicas").
    Footer {
        hints: loader.item && loader.item.hints !== undefined ? loader.item.hints
                                                                     : [{ btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
    }
}
