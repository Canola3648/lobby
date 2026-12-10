// Primeiro boot (mockup PrimeiroBoot.dc.html): boas-vindas, administrador
// (só se ainda não for), perfil e "Tudo pronto". Começar vai direto à Home.
import QtQuick
import Lobby.Shell

Item {
    id: view
    objectName: "firstBootScreen"
    width: Theme.referenceWidth
    height: Theme.referenceHeight

    signal done()

    // Decidido na abertura: se já é administrador, o passo some.
    readonly property bool needsAdmin: !adminStart
    property bool adminStart: true
    readonly property var steps: needsAdmin ? ["welcome", "admin", "profile", "ready"] : ["welcome", "profile", "ready"]
    property int step: 0
    readonly property string current: steps[step]
    readonly property int stepCount: steps.length - 1
    readonly property var titles: ({ welcome: qsTr("Welcome"), admin: qsTr("Administrator"), profile: qsTr("Your profile"), ready: qsTr("Setup complete") })

    // Administrador: pendente, feito, pulado.
    property string adminState: "pending"
    property string adminError: ""

    // Perfil
    readonly property var colors: ["#E0683A", "#2F5FD0", "#7A44C9", "#1C7F72", "#B83A3A", "#9A6A12", "#3E6B3A", "#8A3B5C"]
    property int colorValue: Math.max(0, colors.indexOf(String(User.iconColor).toUpperCase()))
    property string nickname: User.nickname
    property bool changePassword: false
    property string profileError: ""

    Component.onCompleted: {
        adminStart = User.admin
        FocusEngine.scope = view
    }

    function goNext() {
        if (Accounts.busy) return
        if (current === "admin" && adminState === "pending") return
        if (current === "profile") { saveProfile(); return }
        if (current === "ready") { finish(); return }
        step = Math.min(steps.length - 1, step + 1)
    }
    function back() {
        if (Accounts.busy || step === 0 || current === "ready") return
        profileError = ""
        step -= 1
    }
    function finish() {
        User.firstBootDone = true
        done()
    }

    function promoteToAdmin() {
        if (rootField.caption === "") { adminError = qsTr("Type the root password."); return }
        adminError = ""
        Accounts.makeAdmin(rootField.caption)
    }

    function saveProfile() {
        const name = nickname.trim()
        const passwordEdited = changePassword && (currentPassword.caption || newPassword.caption || passwordConfirm.caption)
        if (!name) { profileError = qsTr("Type a nickname."); return }
        if (passwordEdited && !currentPassword.caption) { profileError = qsTr("Type the current password."); return }
        if (passwordEdited && newPassword.caption.length < 4) { profileError = qsTr("The new password must have at least 4 characters."); return }
        if (passwordEdited && newPassword.caption !== passwordConfirm.caption) { profileError = qsTr("The new passwords do not match."); return }
        profileError = ""
        if (passwordEdited) { Accounts.changePassword(currentPassword.caption, newPassword.caption); return }
        recordProfile()
    }
    function recordProfile() {
        User.nickname = nickname.trim()
        User.iconColor = colors[colorValue]
        step = steps.indexOf("ready")
        Qt.callLater(() => FocusEngine.select(startButton))
    }

    Connections {
        target: Accounts
        function onEnded(operation, ok, message) {
            if (operation === "admin") {
                if (ok) { view.adminState = "done"; rootField.caption = ""; User.updateAdmin() }
                else view.adminError = message
            } else if (operation === "password") {
                if (ok) view.recordProfile()
                else view.profileError = message
            }
        }
    }

    Connections {
        target: Input
        enabled: !Keyboard.isOpen
        function onActionFired(action) {
            if (action === Input.Back) view.back()
            // Passos sem itens para escolher: A avança.
            else if (action === Input.Confirm && !FocusEngine.current) view.goNext()
            else if (action === Input.Plus && view.current === "profile") view.goNext()
        }
    }

    // Ao trocar de passo, seleciona o primeiro item dele (ou nenhum).
    onStepChanged: Qt.callLater(() => FocusEngine.selectInitial())
    onAdminStateChanged: Qt.callLater(() => FocusEngine.selectInitial())

    // Cabeçalho
    Item {
        x: 28; width: parent.width - 56; height: 72
        Text {
            x: 16; anchors.verticalCenter: parent.verticalCenter
            text: view.titles[view.current]
            color: Theme.text
            font { pixelSize: 22; weight: Font.Medium }
        }
        Row {
            anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter }
            spacing: 10
            Text {
                text: qsTr("Step ") + Math.min(view.step + 1, view.stepCount) + qsTr(" of ") + view.stepCount
                color: Theme.secondaryText
                font.pixelSize: 14
                rightPadding: 6
            }
            Repeater {
                model: view.stepCount
                Rectangle {
                    required property int index
                    anchors.verticalCenter: parent.verticalCenter
                    width: 10; height: 10; radius: 5
                    color: index <= Math.min(view.step, view.stepCount - 1) ? Theme.accent : Theme.divider
                }
            }
        }
        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.line }
    }

    // Conteúdo
    Item {
        id: content
        y: 73; width: parent.width; height: parent.height - 73 - 65

        // Boas-vindas
        Item {
            anchors.fill: parent
            visible: view.current === "welcome"
            Column {
                x: 80; y: 72; width: 320
                spacing: 16
                Text {
                    text: qsTr("Hello, ") + User.systemName + "."
                    color: Theme.text
                    font { pixelSize: 60; weight: Font.Bold; letterSpacing: -1 }
                }
                Text {
                    width: 320
                    text: qsTr("Welcome to Lobby. Your Linux is already set up, so there are just a few more steps.")
                    color: Theme.softText
                    font.pixelSize: 18
                    lineHeight: 1.3
                    wrapMode: Text.WordWrap
                }
            }
            Column {
                x: 460; y: 56; width: parent.width - 460 - 120
                Text {
                    leftPadding: 16; bottomPadding: 10
                    text: qsTr("We found these settings on your system")
                    color: Theme.secondaryText
                    font.pixelSize: 14
                }
                Repeater {
                    model: [
                        { label: qsTr("Language"), value: SystemState.language },
                        { label: qsTr("Time zone"), value: SystemState.clockTimezone },
                        { label: qsTr("Network"), value: SystemState.networkName || qsTr("Not connected") },
                        { label: qsTr("User"), value: User.login }
                    ]
                    Item {
                        required property var modelData
                        width: parent.width; height: 54
                        Text { x: 16; anchors.verticalCenter: parent.verticalCenter; text: parent.modelData.label; color: Theme.text; font.pixelSize: 18 }
                        Text { anchors { right: parent.right; rightMargin: 16; verticalCenter: parent.verticalCenter } text: parent.modelData.value; color: Theme.accent; font.pixelSize: 16 }
                        Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.weakLine }
                    }
                }
                Text {
                    leftPadding: 16; topPadding: 16
                    text: qsTr("You can change all of this later in System Settings.")
                    color: Theme.secondaryText
                    font.pixelSize: 14
                }
            }
        }

        // Administrador
        Item {
            anchors.fill: parent
            visible: view.current === "admin"
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 48; width: 600
                height: adminColumn.height + 64
                color: Theme.selected
                Column {
                    id: adminColumn
                    x: 40; y: 32; width: parent.width - 80
                    spacing: 16
                    Row {
                        spacing: 16
                        Image { width: 40; height: 40; sourceSize: Qt.size(80, 80); source: "qrc:/lblaunch/icons/admin.svg" }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: qsTr("Make ") + User.systemName + qsTr(" an administrator?")
                            color: Theme.text
                            font { pixelSize: 24; weight: Font.DemiBold }
                        }
                    }
                    Column {
                        width: parent.width
                        spacing: 8
                        visible: view.adminState === "pending"
                        Text {
                            width: parent.width
                            text: qsTr("Your user is not an administrator yet. Without it, Lobby will ask for the root password every time it installs system updates and packages.")
                            color: Theme.softText; font.pixelSize: 16; lineHeight: 1.25; wrapMode: Text.WordWrap
                            bottomPadding: 12
                        }
                        InputField {
                            id: rootField
                            objectName: "rootField"
                            width: parent.width
                            label: qsTr("Root password")
                            placeholder: qsTr("Type the root password")
                            question: qsTr("Enter the root password.")
                            password: true
                            isEnabled: view.current === "admin" && view.adminState === "pending" && !Accounts.busy
                            initial: true
                        }
                        Text {
                            height: 20
                            text: Accounts.busy ? qsTr("Checking...") : view.adminError
                            color: Accounts.busy ? Theme.secondaryText : Theme.error
                            font.pixelSize: 14
                        }
                        Row {
                            width: parent.width
                            spacing: 14
                            DialogButton {
                                objectName: "notNowButton"
                                width: (parent.width - 14) / 2
                                caption: qsTr("Not now")
                                isEnabled: view.current === "admin" && view.adminState === "pending" && !Accounts.busy
                                onConfirmed: view.adminState = "skipped"
                            }
                            DialogButton {
                                objectName: "makeAdminButton"
                                width: (parent.width - 14) / 2
                                caption: qsTr("Make administrator")
                                primary: true
                                isEnabled: view.current === "admin" && view.adminState === "pending" && !Accounts.busy
                                onConfirmed: view.promoteToAdmin()
                            }
                        }
                    }
                    Column {
                        width: parent.width
                        spacing: 10
                        visible: view.adminState === "done"
                        Text { text: User.systemName + qsTr(" is now an administrator."); color: Theme.accent; font.pixelSize: 18 }
                        Text {
                            width: parent.width; wrapMode: Text.WordWrap
                            text: qsTr("From now on, updates and packages ask for your own password. It takes effect at the next login.")
                            color: Theme.softText; font.pixelSize: 15
                        }
                    }
                    Text {
                        width: parent.width; wrapMode: Text.WordWrap
                        visible: view.adminState === "skipped"
                        text: qsTr("All right. You can do this later in System Settings, under Users.")
                        color: Theme.softText; font.pixelSize: 16
                    }
                }
            }
        }

        // Perfil
        Item {
            anchors.fill: parent
            visible: view.current === "profile"
            readonly property bool isActive: visible
            Column {
                x: 120; y: 32; width: 420
                spacing: 12
                Text { text: qsTr("Choose an icon"); color: Theme.secondaryText; font.pixelSize: 14 }
                Grid {
                    columns: 4
                    spacing: 14
                    Repeater {
                        model: view.colors
                        FocusableArea {
                            id: colorOption
                            required property string modelData
                            required property int index
                            objectName: "color" + index
                            width: (420 - 3 * 14) / 4; height: width
                            isEnabled: view.current === "profile" && !Accounts.busy
                            initial: index === view.colorValue
                            onConfirmed: view.colorValue = index
                            Rectangle {
                                anchors.fill: parent
                                radius: width / 2
                                color: colorOption.modelData
                                border { color: view.colorValue === colorOption.index ? Theme.accent : "transparent"; width: 4 }
                                Rectangle {
                                    visible: view.colorValue === colorOption.index
                                    anchors { fill: parent; margins: 4 }
                                    radius: width / 2
                                    color: "transparent"
                                    border { color: Theme.background; width: 3 }
                                }
                                Text {
                                    anchors.centerIn: parent
                                    text: (view.nickname.trim().charAt(0) || "A").toUpperCase()
                                    color: "white"
                                    font { pixelSize: 32; weight: Font.Bold }
                                }
                            }
                            // Anel de seleção do cursor (fora do círculo).
                            Rectangle {
                                anchors { fill: parent; margins: -6 }
                                radius: width / 2
                                visible: colorOption.selected
                                color: "transparent"
                                border { color: Theme.accent; width: 3 }
                            }
                        }
                    }
                }
            }
            Column {
                x: 120 + 420 + 56; y: 32; width: parent.width - x - 120
                spacing: 14
                InputField {
                    id: nicknameField
                    objectName: "nicknameField"
                    width: parent.width
                    label: qsTr("Nickname")
                    question: qsTr("Enter a nickname.")
                    caption: view.nickname
                    max: 20
                    isEnabled: view.current === "profile" && !Accounts.busy
                    onEdited: view.nickname = caption
                }
                Text { text: qsTr("It came from your Linux user. Change it only if you want."); color: Theme.secondaryText; font.pixelSize: 13 }
                FocusableArea {
                    id: passwordRow
                    objectName: "passwordRow"
                    width: parent.width; height: 52
                    isEnabled: view.current === "profile" && !Accounts.busy
                    onConfirmed: view.changePassword = !view.changePassword
                    Rectangle { width: parent.width; height: 1; color: Theme.weakLine }
                    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: 1; color: Theme.weakLine }
                    Rectangle {
                        anchors.fill: parent
                        color: "transparent"
                        visible: passwordRow.selected
                        border { color: Theme.accent; width: 3 }
                    }
                    Text { x: 12; anchors.verticalCenter: parent.verticalCenter; text: qsTr("Password"); color: Theme.text; font.pixelSize: 17 }
                    Text {
                        anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
                        text: view.changePassword ? qsTr("Keep the current password") : qsTr("Change password")
                        color: Theme.accent; font.pixelSize: 16
                    }
                }
                InputField {
                    id: currentPassword
                    objectName: "currentPassword"
                    visible: view.changePassword
                    width: parent.width
                    label: qsTr("Current password"); password: true; fontSize: 17
                    question: qsTr("Enter the current password.")
                    isEnabled: visible && view.current === "profile" && !Accounts.busy
                }
                Row {
                    visible: view.changePassword
                    width: parent.width
                    spacing: 14
                    InputField {
                        id: newPassword
                        objectName: "newPassword"
                        width: (parent.width - 14) / 2
                        label: qsTr("New password"); password: true; fontSize: 17
                        question: qsTr("Enter the new password.")
                        isEnabled: parent.visible && view.current === "profile" && !Accounts.busy
                    }
                    InputField {
                        id: passwordConfirm
                        objectName: "passwordConfirm"
                        width: (parent.width - 14) / 2
                        label: qsTr("Confirm"); password: true; fontSize: 17
                        question: qsTr("Confirm the new password.")
                        isEnabled: parent.visible && view.current === "profile" && !Accounts.busy
                    }
                }
                Text {
                    objectName: "profileError"
                    height: 20
                    text: Accounts.busy ? qsTr("Changing the password...") : view.profileError
                    color: Accounts.busy ? Theme.secondaryText : Theme.error
                    font.pixelSize: 14
                }
            }
        }

        // Tudo pronto
        Column {
            anchors.centerIn: parent
            visible: view.current === "ready"
            spacing: 0
            Avatar {
                anchors.horizontalCenter: parent.horizontalCenter
                size: 140
                colorValue: view.colors[view.colorValue]
                nickname: view.nickname
                admin: false
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 24
                text: qsTr("All set, ") + (view.nickname.trim() || User.systemName) + "!"
                color: Theme.text
                font { pixelSize: 40; weight: Font.Bold }
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                topPadding: 12; bottomPadding: 32
                text: qsTr("Lobby is set up. Your games and apps will show up on the Home screen.")
                color: Theme.softText
                font.pixelSize: 18
            }
            DialogButton {
                id: startButton
                objectName: "startButton"
                anchors.horizontalCenter: parent.horizontalCenter
                width: 240
                caption: qsTr("Get started")
                primary: true
                isEnabled: view.current === "ready"
                onConfirmed: view.finish()
            }
        }
    }

    Footer {
        hints: {
            const d = []
            if (view.step > 0 && view.current !== "ready") d.push({ btn: "B", caption: qsTr("Back") })
            if (view.current === "profile") d.push({ btn: "+", caption: qsTr("Save") })
            else if (view.current === "admin" && view.adminState === "pending") d.push({ btn: "A", caption: "OK" })
            else if (view.current !== "ready") d.push({ btn: "A", caption: "OK" })
            return d
        }
    }
}
