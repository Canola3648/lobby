// Novidades (mockup): notícias dos canais seguidos em cartões, 3 por linha,
// "Em destaque" (as 3 mais novas) e "Mais recentes". A abre a notícia; Y ou
// "Procurar canais" abre a lista de canais, onde A segue ou deixa de seguir.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "newsScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal back()
    signal openAddress(string address)

    // "lista", "canais" ou "noticia".
    property string mode: "list"
    property var article: null
    readonly property var items: News.items
    readonly property var featured: items.slice(0, 3)
    readonly property var recent: items.slice(3)
    // Canais com novidade ainda não vista (selo "Novo" no cabeçalho).
    readonly property var newChannels: News.channels.filter(c => c.newOne && c.following)
    // Filtro da lista de canais: 0 = todos, 1 = seguidos.
    property int channelsFilter: 0
    property FocusableArea backTo: null
    // Item selecionado, para voltar a ele quando a lista se refaz (feed chegou, seguiu um canal).
    property string currentKey: ""
    function reselect(item, key) {
        if (key === currentKey) Qt.callLater(() => { if (item && (FocusEngine.current === null || !FocusEngine.current.visible || FocusEngine.current.key !== key)) FocusEngine.select(item) })
    }

    Component.onCompleted: {
        News.refresh()
        Qt.callLater(() => goToList(null))
    }
    Component.onDestruction: News.markSeen()

    function goToList(targetItem) {
        mode = "list"
        FocusEngine.scope = content
        FocusEngine.select(targetItem ?? initialCard() ?? channelsButton)
    }
    function initialCard() { return highlightsRep.count > 0 ? highlightsRep.itemAt(0) : null }
    function openArticle(n, card) {
        article = n
        backTo = card
        mode = "article"
        FocusEngine.scope = articlePage
        flickText.contentY = 0
    }
    function openChannels() {
        backTo = FocusEngine.current
        mode = "channels"
        FocusEngine.scope = channelsList
        Qt.callLater(() => { if (channelsRep.count > 0) FocusEngine.select(channelsRep.itemAt(0)) })
    }

    Connections {
        target: Input
        enabled: !Input.cardOpen
        function onActionFired(action) {
            if (view.mode === "article") {
                if (action === Input.Back) view.goToList(view.backTo)
                else if (action === Input.ActionX && view.article && view.article.link) view.openAddress(view.article.link)
                else if (action === Input.Down) flickText.scroll(80)
                else if (action === Input.Up) flickText.scroll(-80)
            } else if (view.mode === "channels") {
                if (action === Input.Back) view.goToList(view.backTo)
                else if (action === Input.ActionY) view.channelsFilter = 1 - view.channelsFilter
            } else {
                if (action === Input.Back) view.back()
                else if (action === Input.ActionY) view.openChannels()
            }
        }
    }

    // --- Lista ----------------------------------------------------------------
    Item {
        id: list
        anchors.fill: parent
        visible: view.mode === "list"

        Item {
            id: content
            anchors.fill: parent

            Item {
                x: 28; width: parent.width - 56; height: 72
                Icon {
                    id: icon
                    x: 16; anchors.verticalCenter: parent.verticalCenter
                    width: 28; height: 28
                    sourceSize: Qt.size(56, 56)
                    source: "qrc:/lblaunch/icons/news.svg"
                }
                Text {
                    anchors { left: icon.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                    text: qsTr("News")
                    color: Theme.text
                    font { pixelSize: 22; weight: Font.Medium }
                }
                Row {
                    anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                    spacing: 12
                    Rectangle {
                        objectName: "newBadge"
                        visible: view.newChannels.length > 0
                        anchors.verticalCenter: parent.verticalCenter
                        width: newRow.width + 18; height: 44
                        color: Theme.lightPanel
                        Row {
                            id: newRow
                            x: 6; anchors.verticalCenter: parent.verticalCenter
                            spacing: 8
                            Repeater {
                                model: view.newChannels.slice(0, 3)
                                ChannelIcon { required property var modelData; channel: modelData; size: 32 }
                            }
                            Text { anchors.verticalCenter: parent.verticalCenter; text: qsTr("New"); color: Theme.accent; font.pixelSize: 15 }
                        }
                    }
                    FocusableArea {
                        id: channelsButton
                        objectName: "channelsButton"
                        width: 250; height: 48
                        onConfirmed: view.openChannels()
                        Rectangle {
                            anchors.fill: parent
                            color: channelsButton.selected ? Theme.selected : "transparent"
                            border { color: channelsButton.selected ? Theme.accent : Theme.text; width: channelsButton.selected ? 3 : 2 }
                        }
                        Text { anchors.centerIn: parent; text: qsTr("Find channels"); color: Theme.text; font.pixelSize: 17 }
                        Rectangle {
                            anchors { right: parent.right; top: parent.top; margins: 4 }
                            width: 16; height: 16; radius: 8
                            color: Theme.text
                            Text { anchors.centerIn: parent; text: "+"; color: Theme.background; font { pixelSize: 12; weight: Font.Bold } }
                        }
                    }
                }
                Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
            }

            Flickable {
                id: flick
                x: 80; y: 72; width: parent.width - 160; height: parent.height - 72 - 64
                contentHeight: columnsBox.height + 24
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                Behavior on contentY { NumberAnimation { duration: 120 } }
                function show(item) {
                    const y = item.mapToItem(columnsBox, 0, 0).y
                    if (y - 40 < contentY) contentY = Math.max(0, y - 40)
                    else if (y + item.height + 12 > contentY + height) contentY = Math.min(contentHeight - height, y + item.height + 12 - height)
                }
                Column {
                    id: columnsBox
                    y: 14
                    width: parent.width
                    spacing: 10
                    GroupTitle { visible: view.featured.length > 0; caption: qsTr("Featured"); height: 30 }
                    Grid {
                        columns: 3; spacing: 12
                        Repeater {
                            id: highlightsRep
                            model: view.featured
                            onItemAdded: (i, item) => view.reselect(item, item.key)
                            NewsCard { required property var modelData; required property int index; objectName: "article" + index; article: modelData }
                        }
                    }
                    GroupTitle { visible: view.recent.length > 0; caption: qsTr("Latest"); height: 40 }
                    Grid {
                        columns: 3; spacing: 12
                        Repeater {
                            model: view.recent
                            onItemAdded: (i, item) => view.reselect(item, item.key)
                            NewsCard { required property var modelData; required property int index; objectName: "article" + (index + 3); article: modelData }
                        }
                    }
                    Text {
                        visible: view.items.length === 0
                        topPadding: 160
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: News.loading ? qsTr("Loading...") : qsTr("Follow a channel to see its news here.")
                        color: Theme.secondaryText
                        font.pixelSize: 18
                    }
                }
            }
        }
        Footer {
            hints: [{ btn: "Y", caption: qsTr("Channel list") }, { btn: "B", caption: qsTr("Back") }, { btn: "A", caption: "OK" }]
        }
    }

    // --- Procurar canais ------------------------------------------------------
    Item {
        anchors.fill: parent
        visible: view.mode === "channels"
        Item {
            x: 28; width: parent.width - 56; height: 72
            Text {
                x: 16; anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Find channels")
                color: Theme.text
                font { pixelSize: 22; weight: Font.Medium }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
        }
        Flickable {
            id: channelsFlick
            x: 28 + 52; y: 72; width: parent.width - 56 - 52 - 380 - 32; height: parent.height - 72 - 64
            contentHeight: channelsList.height + 48
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Column {
                id: channelsList
                y: 24
                width: parent.width
                spacing: 10
                Text { text: qsTr("If you follow a channel, you'll see its latest news."); color: Theme.softText; font.pixelSize: 17; bottomPadding: 8 }
                Repeater {
                    id: channelsRep
                    model: News.channels.filter(c => view.channelsFilter === 0 || c.following)
                    onItemAdded: (i, item) => view.reselect(item, item.key)
                    FocusableArea {
                        id: channelRow
                        required property var modelData
                        readonly property string key: "canal:" + modelData.id
                        objectName: "channel_" + modelData.id
                        width: channelsList.width; height: 92
                        onConfirmed: News.follow(modelData.id, !modelData.following)
                        onSelectedChanged: if (selected) {
                            view.currentKey = key
                            const y = mapToItem(channelsList, 0, 0).y
                            if (y < channelsFlick.contentY) channelsFlick.contentY = Math.max(0, y - 24)
                            else if (y + height > channelsFlick.contentY + channelsFlick.height) channelsFlick.contentY = y + height - channelsFlick.height + 24
                        }
                        Rectangle {
                            anchors.fill: parent
                            color: Theme.lightPanel
                            border { color: channelRow.selected ? Theme.accent : "transparent"; width: 4 }
                        }
                        ChannelIcon { x: 20; anchors.verticalCenter: parent.verticalCenter; channel: channelRow.modelData; size: 56 }
                        Column {
                            x: 20 + 56 + 18; anchors.verticalCenter: parent.verticalCenter
                            spacing: 4
                            Text { text: channelRow.modelData.name; color: Theme.text; font.pixelSize: 20 }
                            Row {
                                spacing: 10
                                Rectangle {
                                    visible: channelRow.modelData.newOne
                                    width: 56; height: 20
                                    color: Theme.accent
                                    Text { anchors.centerIn: parent; text: qsTr("New"); color: Theme.background; font.pixelSize: 13 }
                                }
                                Text { text: channelRow.modelData.publisher; color: Theme.secondaryText; font.pixelSize: 14 }
                            }
                        }
                        Text {
                            objectName: "following"
                            visible: channelRow.modelData.following
                            anchors { right: parent.right; rightMargin: 20; bottom: parent.bottom; bottomMargin: 14 }
                            text: qsTr("Following")
                            color: Theme.softText
                            font.pixelSize: 14
                        }
                    }
                }
            }
        }
        Rectangle {
            x: parent.width - 28 - 380; y: 72; width: 380; height: parent.height - 72 - 64
            color: Theme.sideMenu
            Column {
                x: 32; y: 28; width: parent.width - 64
                spacing: 16
                Text { text: qsTr("Show"); color: Theme.secondaryText; font.pixelSize: 17 }
                Rectangle { width: parent.width; height: 1; color: Theme.line }
                Repeater {
                    model: [qsTr("All channels"), qsTr("Followed channels")]
                    Row {
                        required property string modelData
                        required property int index
                        spacing: 14
                        Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 14; height: 14; radius: 7
                            color: view.channelsFilter === index ? Theme.accent : Theme.disabledText
                        }
                        Text {
                            text: modelData; color: Theme.text; font.pixelSize: 17
                            MouseArea { anchors.fill: parent; onClicked: view.channelsFilter = index }
                        }
                    }
                }
            }
        }
        Footer {
            hints: [{ btn: "Y", caption: view.channelsFilter === 0 ? qsTr("Followed only") : qsTr("All channels") }, { btn: "B", caption: qsTr("Back") },
                    { btn: "A", caption: qsTr("Follow") }]
        }
    }

    // --- Notícia --------------------------------------------------------------
    Item {
        id: articlePage
        objectName: "articlePage"
        anchors.fill: parent
        visible: view.mode === "article"
        Item {
            x: 28; width: parent.width - 56; height: 72
            ChannelIcon {
                id: articleIcon
                x: 16; anchors.verticalCenter: parent.verticalCenter
                channel: view.article ? { colorValue: view.article.channelColor, tint: view.article.channelTint, initial: view.article.initial } : null
                size: 40
            }
            Text {
                anchors { left: articleIcon.right; leftMargin: 14; verticalCenter: parent.verticalCenter }
                text: view.article ? view.article.channelName : ""
                color: Theme.text
                font { pixelSize: 20; weight: Font.Medium }
            }
            Rectangle { anchors { left: parent.left; right: parent.right; bottom: parent.bottom } height: 1; color: Theme.line }
        }
        Flickable {
            id: flickText
            x: 160; y: 72; width: parent.width - 320; height: parent.height - 72 - 64
            contentHeight: body.height + 56
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            Behavior on contentY { NumberAnimation { duration: 120 } }
            function scroll(d) { contentY = Math.max(0, Math.min(contentHeight - height, contentY + d)) }
            Column {
                id: body
                y: 28
                width: parent.width
                spacing: 12
                Rectangle {
                    width: parent.width; height: 300
                    color: view.article ? view.article.colorValue : "transparent"
                    Text {
                        anchors.centerIn: parent
                        width: parent.width - 80
                        horizontalAlignment: Text.AlignHCenter
                        text: view.article ? view.article.artwork : ""
                        color: "white"
                        font { pixelSize: 40; weight: Font.Bold }
                        wrapMode: Text.WordWrap
                    }
                }
                Text {
                    objectName: "articleTitle"
                    width: parent.width; topPadding: 12
                    text: view.article ? view.article.title : ""
                    color: Theme.text
                    font { pixelSize: 28; weight: Font.DemiBold }
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                }
                Text {
                    text: view.article ? view.article.dateText : ""
                    color: Theme.secondaryText
                    font.pixelSize: 14
                }
                Text {
                    width: parent.width; topPadding: 4
                    text: view.article ? view.article.caption : ""
                    color: Theme.softText
                    font.pixelSize: 17
                    lineHeight: 1.5
                    wrapMode: Text.WordWrap
                }
                Text {
                    visible: view.article !== null && view.article.link !== ""
                    width: parent.width; topPadding: 12
                    text: view.article ? qsTr("Read more at ") + view.article.link : ""
                    color: Theme.secondaryText
                    font.pixelSize: 14
                    elide: Text.ElideRight
                }
            }
        }
        Footer {
            hints: view.article && view.article.link ? [{ btn: "X", caption: qsTr("Open in the browser") }, { btn: "B", caption: qsTr("Back") }]
                                                     : [{ btn: "B", caption: qsTr("Back") }]
        }
    }

    // --- Componentes ----------------------------------------------------------
    component ChannelIcon: Rectangle {
        property var channel: null
        property int size: 40
        width: size; height: size; radius: size / 2
        color: channel ? channel.colorValue : "transparent"
        Text {
            anchors.centerIn: parent
            text: parent.channel ? parent.channel.initial : ""
            color: parent.channel ? parent.channel.tint : "white"
            font { pixelSize: Math.round(parent.size * 0.42); weight: Font.Bold }
        }
    }

    component NewsCard: FocusableArea {
        id: card
        property var article
        readonly property string key: "article:" + article.channel + ":" + article.title
        width: (columnsBox.width - 24) / 3; height: 186 + 92
        onConfirmed: view.openArticle(article, card)
        onSelectedChanged: if (selected) { view.currentKey = key; flick.show(card) }
        Rectangle { anchors.fill: parent; color: Theme.lightPanel }
        Rectangle {
            width: parent.width; height: 186
            color: card.article.colorValue
            Text {
                anchors.centerIn: parent
                width: parent.width - 40
                horizontalAlignment: Text.AlignHCenter
                text: card.article.artwork
                color: "white"
                font { pixelSize: 26; weight: Font.Bold }
                wrapMode: Text.WordWrap
                maximumLineCount: 3
                elide: Text.ElideRight
            }
        }
        ChannelIcon {
            x: 14; y: 186 + 12
            channel: ({ colorValue: card.article.channelColor, tint: card.article.channelTint, initial: card.article.initial })
            size: 40
        }
        Text {
            x: 14 + 40 + 12; y: 186 + 12
            width: parent.width - x - 14
            text: card.article.title
            color: Theme.text
            font.pixelSize: 16
            lineHeight: 1.15
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border { color: card.selected ? Theme.accent : "transparent"; width: 4 }
        }
    }
}
