// Tela de bloqueio: "Em destaque" à esquerda, botão Home no centro e
// "Continuar". Para entrar: apertar o mesmo botão três vezes.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "lockScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal unlocked()
    signal openFeatured()

    // 0 = parada; 1 = pedindo os três toques.
    property int step: 0
    property int touches: 0
    property int lastAction: -1

    // Conteúdo provisório até as Novidades existirem (fase 6).
    readonly property var featured: [
        { label: qsTr("Headlines"), title: qsTr("[News title]"), colorValue: "#8A3B5C" },
        { label: qsTr("Available now"), title: qsTr("[Game name]"), colorValue: "#2F5FA8" },
        { label: qsTr("Updates"), title: qsTr("[System news]"), colorValue: "#3E6B3A" }
    ]

    // Valor usado para cliques do mouse no botão Home.
    readonly property int homeClick: 1000

    function proceed() { step = 1; touches = 0; lastAction = -1 }
    function sleepAgain() { step = 0; touches = 0; lastAction = -1 }
    function press(action) {
        if (action === lastAction) touches += 1
        else { lastAction = action; touches = 1 }
        if (touches >= 3) { touches = 0; unlocked() }
    }

    Component.onCompleted: FocusEngine.scope = view

    Connections {
        target: Input
        function onActionFired(action) {
            if (view.step === 0) {
                if (action === Input.Confirm) view.proceed()
                else if (action === Input.ActionY) view.openFeatured()
            } else {
                if (action === Input.Back) view.sleepAgain()
                else view.press(action)
            }
        }
    }

    StatusBar {
        anchors { right: parent.right; rightMargin: 48 }
        y: (88 - height) / 2
    }

    component HomeButton: Rectangle {
        width: 124; height: 124; radius: 62
        color: "transparent"
        border { color: Theme.text; width: 6 }
        Image {
            anchors.centerIn: parent
            width: 58; height: 58
            sourceSize: Qt.size(116, 116)
            source: "qrc:/lblaunch/icons/home.svg"
        }
    }

    // Etapa 0: parada
    Item {
        anchors.fill: parent
        visible: view.step === 0

        Rectangle {
            width: 300; height: parent.height
            color: "#1E1E22"
            Column {
                x: 28; y: 28
                spacing: 14
                Repeater {
                    model: view.featured
                    Row {
                        required property var modelData
                        spacing: 14
                        Rectangle {
                            width: 220; height: 168
                            color: parent.modelData.colorValue
                            Column {
                                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: 14 }
                                spacing: 4
                                Text {
                                    text: parent.parent.parent.modelData.label.toUpperCase()
                                    color: Qt.rgba(1, 1, 1, 0.85)
                                    font { pixelSize: 12; letterSpacing: 0.5 }
                                }
                                Text {
                                    width: parent.width
                                    elide: Text.ElideRight
                                    text: parent.parent.parent.modelData.title
                                    color: "white"
                                    font { pixelSize: 18; weight: Font.Bold }
                                }
                            }
                        }
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 8; height: 8; radius: 4
                            color: Theme.accent
                        }
                    }
                }
            }
            Row {
                x: 28; y: parent.height - 26 - height
                spacing: 10
                Glyph { btn: "Y"; size: 30; textColor: "#1E1E22"; anchors.verticalCenter: parent.verticalCenter }
                Text { text: qsTr("Featured"); color: Theme.text; font.pixelSize: 22 }
                TapHandler { onTapped: view.openFeatured() }
            }
        }

        HomeButton {
            objectName: "idleHomeButton"
            x: 300 + (parent.width - 300 - width) / 2; y: 252
            TapHandler { onTapped: view.proceed() }
        }
        Row {
            x: 300 + (parent.width - 300 - width) / 2; y: parent.height - 26 - height
            spacing: 10
            Glyph { btn: "A"; size: 30; anchors.verticalCenter: parent.verticalCenter }
            Text { text: qsTr("Continue"); color: Theme.text; font.pixelSize: 22 }
            TapHandler { onTapped: view.proceed() }
        }
    }

    // Etapa 1: três toques
    Item {
        anchors.fill: parent
        visible: view.step === 1

        HomeButton {
            objectName: "unlockHomeButton"
            x: (parent.width - width) / 2; y: 252
            TapHandler { onTapped: view.press(view.homeClick) }
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: points.y - 12 - height
            text: qsTr("Press the same button three times.")
            color: Theme.text
            font.pixelSize: 24
        }
        Row {
            id: points
            objectName: "points"
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - 40 - height
            spacing: 14
            Repeater {
                model: 3
                Rectangle {
                    required property int index
                    width: 14; height: 14; radius: 7
                    color: index < view.touches ? Theme.text : "transparent"
                    border { color: Theme.text; width: 2 }
                }
            }
        }
        Row {
            x: 28; y: parent.height - 26 - height
            spacing: 8
            Glyph { btn: "B"; size: 24; anchors.verticalCenter: parent.verticalCenter }
            Text { text: qsTr("Back"); color: Theme.text; font.pixelSize: 18 }
            TapHandler { onTapped: view.sleepAgain() }
        }
    }
}
