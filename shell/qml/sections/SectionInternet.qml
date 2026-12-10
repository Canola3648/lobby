// Configurações > Internet: "Configurações de internet" (redes registradas e
// encontradas), "Testar conexão" e o estado da conexão em tabela.
import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    readonly property string connection: SystemState.network === SystemState.Cable ? "Conexão por cabo"
                                    : SystemState.network === SystemState.Wifi ? "Conexão por rede Wi-Fi" : "Sem conexão"
    property string chosenNetwork: ""

    function signalIcon(sig) {
        const base = "qrc:/lblaunch/icons/"
        return base + (sig >= 67 ? "wifi-3.svg" : sig >= 34 ? "wifi-2.svg" : sig > 0 ? "wifi-1.svg" : "wifi-0.svg")
    }

    function chooseNetwork(r) {
        if (Networks.connecting) return
        if (r.connected) {
            view.choose(r.ssid, ["Desconectar", "Esquecer esta rede"], -1, (i) => {
                if (i === 0) Networks.disconnectFrom()
                else view.confirm("Esquecer a rede " + r.ssid + "?", "Esquecer", () => Networks.forget(r.ssid))
            })
        } else if (r.saved) {
            const near = r.inRange !== false
            view.choose(r.ssid, near ? ["Conectar a esta rede", "Esquecer esta rede"] : ["Esquecer esta rede"], -1, (i) => {
                if (near && i === 0) Networks.connectTo(r.ssid, "")
                else view.confirm("Esquecer a rede " + r.ssid + "?", "Esquecer", () => Networks.forget(r.ssid))
            }, near ? "" : "Esta rede não está ao alcance agora.")
        } else if (!r.supported) {
            view.notify("Redes " + r.security + " ainda não são suportadas pelo Lobby.")
        } else if (!r.secured) {
            Networks.connectTo(r.ssid, "")
        } else {
            // Senha pelo teclado na tela; OK conecta.
            chosenNetwork = r.ssid
            networkPasswordField.caption = ""
            Keyboard.open(networkPasswordField)
        }
    }

    // Campo invisível que o teclado na tela edita (a senha nunca aparece na lista).
    InputField {
        id: networkPasswordField
        objectName: "networkPasswordField"
        visible: false
        password: true
        max: 63
        question: sectionItem.chosenNetwork + "\nInsira a senha."
        onEdited: if (caption !== "") { Networks.connectTo(sectionItem.chosenNetwork, caption); caption = "" }
    }

    SettingRow {
        objectName: "row_internetSettings"
        label: "Configurações de internet"
        onConfirmed: { Networks.search(); sectionItem.view.openSubscreen(label, wifi) }
    }
    SettingRow {
        objectName: "row_test"
        label: "Testar conexão"
        onConfirmed: { ConnectionTest.launch(); sectionItem.view.openSubscreen("Teste de conexão", test) }
    }
    Connections {
        target: Networks
        function onConnectionDone(ok, message) { sectionItem.view.notify(message) }
    }

    Item { width: 1; height: 22 }
    // O bloco inteiro pode ser selecionado: assim o controle rola até o fim
    // da tabela (só leitura, A não faz nada).
    FocusableArea {
        id: currentState
        objectName: "connectionState"
        width: parent.width
        height: table.height
        Column {
            id: table
            width: parent.width
            TableRow {
                objectName: "info_connection"
                title: true
                shaded: true
                label: "Estado da conexão"
                value: sectionItem.connection
            }
            Column {
                x: 40; width: parent.width - 40
                readonly property bool wifi: SystemState.network === SystemState.Wifi
                readonly property var savedData: [
                    { r: "Endereço MAC", v: Internet.macAddress },
                    { r: "Rede sem fio", v: wifi ? SystemState.networkName : "" },
                    { r: "Segurança", v: wifi ? Networks.currentSecurity : "" },
                    { r: "Banda de frequência", v: wifi ? (Networks.wifiDetails.bandOf ?? "") : "" },
                    { r: "Canal", v: wifi && Networks.wifiDetails.channel ? String(Networks.wifiDetails.channel) : "" },
                    { r: "Intensidade do sinal", v: wifi && Networks.wifiDetails.sig !== undefined ? "sig" : "" },
                    { r: "Endereço IP", v: Internet.ipAddress },
                    { r: "Máscara de sub-rede", v: Internet.mask },
                    { r: "Gateway", v: Internet.gateway },
                    { r: "DNS primário", v: Internet.primaryDns },
                    { r: "DNS secundário", v: Internet.secondaryDns }
                ].filter(d => d.v !== "")
                Repeater {
                    model: parent.savedData
                    TableRow {
                        required property var modelData
                        required property int index
                        objectName: "info_" + modelData.r
                        shaded: index % 2 === 0
                        label: modelData.r
                        value: modelData.v === "sig" ? "" : modelData.v
                        icon: modelData.v === "sig" ? sectionItem.signalIcon(Networks.wifiDetails.sig) : ""
                    }
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            visible: currentState.selected
            border { color: Theme.accent; width: 3 }
        }
    }

    // Uma rede na lista: ícones de sinal e cadeado; o círculo com o visto,
    // fora da linha, marca a rede em uso.
    component NetworkRow: Item {
        id: item
        property var network: ({})
        property bool cable: false
        property bool inUse: cable ? SystemState.network === SystemState.Cable : network.connected === true
        signal chosen()
        width: parent ? parent.width : 920
        height: networkRow.height
        SettingRow {
            id: networkRow
            objectName: item.cable ? "network_cable" : "network_" + item.network.ssid
            width: parent.width - 64
            rowStyle: "subscreen"
            label: item.cable ? "Conexão por cabo" : item.network.ssid
            isEnabled: !Networks.connecting
            onConfirmed: item.chosen()
            Row {
                visible: !item.cable
                spacing: 16
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: item.network.inRange !== false
                    width: 26; height: 21
                    sourceSize: Qt.size(52, 42)
                    source: sectionItem.signalIcon(item.network.sig ?? 0)
                }
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    opacity: item.network.secured === true ? 1 : 0 // guarda o lugar: os ícones de sinal ficam alinhados
                    width: 17; height: 21
                    sourceSize: Qt.size(34, 42)
                    source: "qrc:/lblaunch/icons/cadeado.svg"
                }
            }
        }
        Rectangle {
            objectName: "inUse"
            visible: item.inUse
            x: networkRow.width + 20; anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 30; radius: 15
            color: Theme.accent
            Text {
                anchors.centerIn: parent
                text: "✓"
                color: Theme.background
                font { pixelSize: 18; weight: Font.Bold }
            }
        }
    }

    // Configurações de internet: redes registradas (salvas) e encontradas.
    Component {
        id: wifi
        Column {
            id: wifiList
            readonly property var hints: Networks.wifiAvailable
                ? [{ btn: "Y", caption: "Atualizar" }, { btn: "B", caption: "Voltar" }, { btn: "A", caption: "OK" }]
                : [{ btn: "B", caption: "Voltar" }, { btn: "A", caption: "OK" }]
            function trigger(action) {
                if (action !== Input.ActionY || !Networks.wifiAvailable) return false
                Networks.search()
                return true
            }
            readonly property var found: Networks.wifiEnabled ? Networks.networks.filter(r => !r.saved) : []

            Message {
                visible: !Networks.wifiAvailable || !Networks.wifiEnabled
                caption: !Networks.wifiAvailable
                       ? "Nenhuma placa Wi-Fi foi encontrada. A conexão por cabo é configurada sozinha ao ligar o cabo."
                       : "O Wi-Fi está desligado (modo avião)."
            }
            SettingRow {
                visible: Networks.wifiAvailable && !Networks.wifiEnabled
                width: parent.width - 64
                rowStyle: "subscreen"
                label: "Ligar o Wi-Fi"
                onConfirmed: Networks.enableWifi(true)
            }
            GroupTitle { caption: "Redes registradas" }
            Repeater {
                model: Networks.wifiEnabled ? Networks.savedNetworks : []
                NetworkRow {
                    required property var modelData
                    network: modelData
                    onChosen: sectionItem.chooseNetwork(modelData)
                }
            }
            NetworkRow {
                cable: true
                onChosen: sectionItem.view.notify(SystemState.network === SystemState.Cable
                    ? "Conectado por cabo. A conexão por cabo é configurada sozinha."
                    : "Nenhum cabo de rede conectado. Ao ligar o cabo, a conexão é configurada sozinha.")
            }
            Item { width: 1; height: 18; visible: Networks.wifiAvailable && Networks.wifiEnabled }
            GroupTitle { visible: Networks.wifiAvailable && Networks.wifiEnabled; caption: "Redes encontradas" }
            Repeater {
                model: wifiList.found
                NetworkRow {
                    required property var modelData
                    network: modelData
                    onChosen: sectionItem.chooseNetwork(modelData)
                }
            }
            Text {
                visible: Networks.wifiAvailable && Networks.wifiEnabled && wifiList.found.length === 0
                x: 18; height: 56
                verticalAlignment: Text.AlignVCenter
                text: "Procurando redes..."
                color: Theme.secondaryText
                font.pixelSize: 17
            }
        }
    }

    // Teste de conexão: etapas em tabela, com o indicador enquanto mede.
    Component {
        id: test
        Column {
            readonly property var hints: [{ btn: "B", caption: "Voltar" }]
            Component.onDestruction: ConnectionTest.cancel()
            Item { width: 1; height: 36 }
            Text {
                objectName: "testState"
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: ConnectionTest.done ? "O teste de conexão foi concluído."
                                             : "Testando a conexão...\nAguarde."
                color: ConnectionTest.done ? Theme.accent : Theme.text
                font.pixelSize: 24
                lineHeight: 1.2
            }
            Item { width: 1; height: 44 }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 700
                readonly property var tableRows: [
                    { r: "Rede", v: SystemState.network === SystemState.Wifi ? SystemState.networkName
                                  : SystemState.network === SystemState.Cable ? "Conexão por cabo" : "-" },
                    { r: "Conexão com a internet", v: ConnectionTest.connection },
                    { r: "Endereço IP global", v: ConnectionTest.ipGlobal },
                    { r: "Tipo de NAT", v: ConnectionTest.natType },
                    { r: "Velocidade de download", v: ConnectionTest.download },
                    { r: "Velocidade de envio", v: ConnectionTest.upload }
                ]
                Repeater {
                    model: parent.tableRows
                    TableRow {
                        required property var modelData
                        required property int index
                        objectName: "test_" + index
                        shaded: index % 2 === 0
                        label: modelData.r
                        value: modelData.v
                        loading: modelData.v === "" && ConnectionTest.isRunning
                    }
                }
            }
            Item { width: 1; height: 30 }
            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: "Downloads em andamento podem deixar o resultado mais lento."
                color: Theme.secondaryText
                font.pixelSize: 16
            }
        }
    }
}
