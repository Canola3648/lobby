// Opções do software (+ com um jogo selecionado na Home). Painel grande por
// cima da Home desfocada: cabeçalho com ícone, nome, versão e origem;
// categorias à esquerda e o conteúdo à direita. Só o que faz sentido no
// Linux: pacote e versão, atualização pelo sistema, gamescope por jogo,
// apagar o software (os dados salvos ficam) e onde estão os dados salvos.
import QtQuick
import Lobby.Shell

Item {
    id: options
    objectName: "gameOptions"
    anchors.fill: parent

    required property var game     // { id, nome, icone, cor }
    signal close()
    signal notify(string caption)

    property var details: ({})
    property bool loading: true
    property string category: "info"
    property string updateResult: ""
    property bool confirmingDelete: false
    property bool deleting: false
    property int gamescopeRevision: 0

    readonly property var categories: [
        { id: "info", name: "Informações do software" },
        { id: "refresh", name: "Atualizar" },
        { id: "manage", name: "Gerenciar software" },
        { id: "savedData", name: "Dados salvos" }
    ]
    readonly property var dividers: [1, 3]
    readonly property bool isPackage: (details.package ?? "") !== ""

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = panel
        Qt.callLater(() => { if (FocusEngine.scope === panel) FocusEngine.select(menu.itemAt(0).area) })
        Library.loadDetails(game.id)
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    Connections {
        target: Library
        function onDetailsReady(id, d) { if (id === options.game.id) { options.details = d; options.loading = false } }
        function onUninstallDone(id, ok, message) {
            if (id !== options.game.id) return
            options.deleting = false
            if (message !== "") options.notify(message)
            if (ok) options.close()
        }
    }
    Connections {
        target: Input
        enabled: !Input.cardOpen && !Keyboard.isOpen && !options.confirmingDelete
        function onActionFired(action) {
            if (action !== Input.Back) return
            // Nas linhas da direita, B volta para a categoria; no menu, fecha.
            if (FocusEngine.current && options.inside(FocusEngine.current, content)) FocusEngine.select(menu.itemAt(options.categoryIndex()).area)
            else options.close()
        }
    }
    function categoryIndex() { return categories.findIndex(c => c.id === category) }
    function inside(item, ancestor) {
        for (let p = item; p; p = p.parent) if (p === ancestor) return true
        return false
    }

    MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: options.close() }

    Rectangle {
        id: panel
        objectName: "gameOptionsPanel"
        x: 120; width: 1040; height: parent.height
        color: Theme.panel
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons; onClicked: (e) => { if (e.button === Qt.RightButton) options.close() } }

        // --- Cabeçalho -------------------------------------------------------
        Rectangle {
            id: gameIcon
            x: 60; y: 18; width: 100; height: 100
            color: options.game.colorValue ?? Theme.lightPanel
            Image {
                anchors.centerIn: parent
                width: 72; height: 72
                sourceSize: Qt.size(144, 144)
                fillMode: Image.PreserveAspectFit
                source: options.game.icon ?? ""
            }
        }
        Column {
            anchors { left: gameIcon.right; leftMargin: 22; verticalCenter: gameIcon.verticalCenter }
            spacing: 6
            Text {
                objectName: "optionsName"
                text: options.game.name
                color: Theme.text
                font.pixelSize: 28
            }
            Row {
                spacing: 14
                Text {
                    text: options.loading ? "Lendo informações…"
                                            : (options.details.version ? "Versão: " + options.details.version : "Versão desconhecida")
                    color: Theme.softText
                    font.pixelSize: 16
                }
                Rectangle { width: 1; height: 18; color: Theme.line; visible: !options.loading }
                Text {
                    visible: !options.loading
                    text: options.details.origin ?? ""
                    color: Theme.softText
                    font.pixelSize: 16
                }
            }
        }
        Rectangle { x: 30; y: 130; width: parent.width - 60; height: 1; color: Theme.text; opacity: 0.6 }

        // --- Categorias ------------------------------------------------------
        Rectangle {
            x: 30; y: 131; width: 330; height: parent.height - 131 - 72
            color: Theme.sideMenu
            opacity: 0.6
        }
        Column {
            x: 52; y: 156
            width: 290
            Repeater {
                id: menu
                model: options.categories
                Column {
                    id: input
                    required property var modelData
                    required property int index
                    readonly property FocusableArea area: item
                    width: 290
                    FocusableArea {
                        id: item
                        objectName: "category_" + input.modelData.id
                        width: 290; height: 62
                        readonly property bool current: options.category === input.modelData.id
                        onSelectedChanged: if (selected) { options.category = input.modelData.id; options.updateResult = "" }
                        Rectangle {
                            anchors.fill: parent
                            color: item.current ? Theme.selected : "transparent"
                            border { color: item.selected ? Theme.accent : "transparent"; width: 4 }
                        }
                        // Barra lateral de quem está aberto.
                        Rectangle { x: 12; width: 4; height: parent.height - 20; anchors.verticalCenter: parent.verticalCenter; color: Theme.accent; visible: item.current }
                        Text {
                            x: 26; width: parent.width - 36
                            anchors.verticalCenter: parent.verticalCenter
                            text: input.modelData.name
                            color: item.current ? Theme.accent : Theme.text
                            font.pixelSize: 19
                            wrapMode: Text.WordWrap
                        }
                    }
                    Item {
                        visible: options.dividers.indexOf(input.index) >= 0 && input.index < options.categories.length - 1
                        width: 290; height: 25
                        Rectangle { x: 6; y: 12; width: 278; height: 1; color: Theme.divider }
                    }
                }
            }
        }

        // --- Conteúdo --------------------------------------------------------
        Item {
            id: content
            objectName: "optionsContent"
            x: 400; y: 160; width: 560; height: parent.height - y - 80

            Text {
                anchors.centerIn: parent
                visible: options.loading
                text: "Lendo informações…"
                color: Theme.softText
                font.pixelSize: 17
            }

            // Informações
            Column {
                visible: options.category === "info" && !options.loading
                width: parent.width
                Repeater {
                    model: [
                        ["Origem", options.details.origin ?? ""],
                        ["Pacote", options.details.package || "—"],
                        ["Versão", options.details.version || "—"],
                        ["Comando", options.details.command ?? ""],
                        ["Atalho", options.details.file ?? ""]
                    ]
                    Item {
                        required property var modelData
                        width: content.width; height: Math.max(62, infoValue.implicitHeight + 28)
                        Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                        Text {
                            x: 14; anchors.verticalCenter: parent.verticalCenter
                            text: modelData[0]
                            color: Theme.text
                            font.pixelSize: 19
                        }
                        Text {
                            id: infoValue
                            anchors { right: parent.right; rightMargin: 14; verticalCenter: parent.verticalCenter }
                            width: parent.width - 170
                            horizontalAlignment: Text.AlignRight
                            text: modelData[1]
                            color: Theme.softText
                            font.pixelSize: 15
                            wrapMode: Text.WrapAnywhere
                            maximumLineCount: 2
                            elide: Text.ElideMiddle
                        }
                    }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
            }

            // Atualizar
            Column {
                visible: options.category === "refresh" && !options.loading
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                OptionItem {
                    objectName: "option_update"
                    caption: "Procurar atualização"
                    onConfirmed: {
                        const d = options.details
                        if (!options.isPackage)
                            options.updateResult = d.origin === "Steam" ? "As atualizações deste software são feitas pela Steam."
                                                      : d.origin === "Flatpak" ? "As atualizações deste software são feitas pelo Flatpak."
                                                      : "Não foi possível saber de onde este software veio."
                        else if (d.candidate && d.candidate !== d.version)
                            options.updateResult = "Há uma versão nova (" + d.candidate + "). Ela será instalada na próxima atualização do sistema."
                        else
                            options.updateResult = "Este software já está na versão mais recente."
                    }
                }
                Description {
                    caption: options.updateResult !== "" ? options.updateResult
                           : "Os jogos instalados pelo sistema são atualizados junto com ele. Aqui você confere se já existe uma versão nova."
                    accent: options.updateResult !== ""
                }
            }

            // Gerenciar
            Column {
                visible: options.category === "manage" && !options.loading
                width: parent.width
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                OptionItem {
                    objectName: "option_gamescope"
                    caption: "Abrir com o gamescope"
                    value: options.gamescopeRevision >= 0 && Library.usesGamescope(options.game.id) ? "Sim" : "Não"
                    isEnabled: Library.gamescopeInstalled()
                    onConfirmed: {
                        Library.setGamescope(options.game.id, !Library.usesGamescope(options.game.id))
                        options.gamescopeRevision++
                    }
                }
                Description {
                    caption: Library.gamescopeInstalled()
                           ? "Abre este jogo dentro do gamescope (escala da imagem e limite de quadros). Use só se o jogo tiver problemas de imagem."
                           : "O gamescope não está instalado neste aparelho."
                }
                Item { width: 1; height: 18 }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                OptionItem {
                    objectName: "option_delete"
                    caption: options.deleting ? "Apagando…" : "Apagar o software"
                    isEnabled: options.isPackage && !options.deleting && Execution.activeId !== options.game.id
                    onConfirmed: options.confirmingDelete = true
                }
                Description {
                    caption: Execution.activeId === options.game.id ? "Feche o software antes de apagá-lo."
                           : options.isPackage ? "Os dados salvos não serão apagados. Para usar o software de novo, será preciso instalá-lo outra vez. Pede a senha de administrador."
                           : "Este software não veio de um pacote do sistema e não pode ser apagado por aqui."
                }
            }

            // Dados salvos
            Column {
                visible: options.category === "savedData" && !options.loading
                width: parent.width
                spacing: 0
                Text {
                    width: parent.width
                    text: "Os dados salvos ficam na pasta pessoal de cada usuário, neste aparelho."
                    color: Theme.text
                    font.pixelSize: 19
                    wrapMode: Text.WordWrap
                    bottomPadding: 22
                }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                Item {
                    width: parent.width; height: 84
                    Avatar { x: 12; anchors.verticalCenter: parent.verticalCenter; size: 60 }
                    Column {
                        x: 88; anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 100
                        spacing: 4
                        Text { text: User.nickname; color: Theme.text; font.pixelSize: 20 }
                        Row {
                            spacing: 6
                            Rectangle {
                                width: 18; height: 18; radius: 9
                                anchors.verticalCenter: parent.verticalCenter
                                color: (options.details.dataFolder ?? "") !== "" ? Theme.accent : Theme.disabledText
                                Text { anchors.centerIn: parent; text: (options.details.dataFolder ?? "") !== "" ? "✓" : "–"; color: Theme.panel; font { pixelSize: 13; weight: Font.Bold } }
                            }
                            Text {
                                objectName: "dataState"
                                text: (options.details.dataFolder ?? "") !== "" ? "Há dados salvos neste aparelho" : "Nenhum dado salvo encontrado"
                                color: Theme.softText
                                font.pixelSize: 16
                            }
                        }
                        Text {
                            visible: (options.details.dataFolder ?? "") !== ""
                            width: parent.width
                            text: options.details.dataFolder ?? ""
                            color: Theme.secondaryText
                            font.pixelSize: 13
                            elide: Text.ElideMiddle
                        }
                    }
                }
                Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
            }
        }

        Footer {
            hints: [{ btn: "B", caption: "Voltar" }, { btn: "A", caption: "OK" }]
        }
    }

    Loader {
        anchors.fill: parent
        active: options.confirmingDelete
        sourceComponent: ConfirmationDialog {
            caption: "Apagar " + options.game.name + "?"
            subtitle: "Os dados salvos serão mantidos."
            image: options.game.icon ?? ""
            imageColor: options.game.colorValue ?? Theme.lightPanel
            okText: "Apagar"
            onOk: { options.confirmingDelete = false; options.deleting = true; Library.uninstall(options.game.id, options.details.package) }
            onCancel: options.confirmingDelete = false
        }
    }

    // Linha que recebe seleção, com valor opcional à direita.
    component OptionItem: FocusableArea {
        id: row
        property string caption: ""
        property string value: ""
        width: content.width; height: 64
        opacity: isEnabled ? 1 : 0.45
        Rectangle {
            anchors.fill: parent
            color: row.selected ? Theme.selected : "transparent"
            border { color: row.selected ? Theme.accent : "transparent"; width: 4 }
        }
        Text { x: 16; anchors.verticalCenter: parent.verticalCenter; text: row.caption; color: Theme.text; font.pixelSize: 21 }
        Text {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            text: row.value; color: Theme.accent; font.pixelSize: 18
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.weakLine; visible: !row.selected }
    }
    component Description: Text {
        property string caption: ""
        property bool accent: false
        width: content.width
        leftPadding: 18; rightPadding: 18; topPadding: 14; bottomPadding: 14
        text: caption
        color: accent ? Theme.text : Theme.softText
        font.pixelSize: 16
        lineHeight: 1.2
        wrapMode: Text.WordWrap
    }
}
