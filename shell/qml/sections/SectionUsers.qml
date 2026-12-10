import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    Component.onCompleted: Users.refresh()

    function actions(u) {
        if (u.self) { view.notify(qsTr("This is your user. To change the nickname, icon or password, use the User page.")); return }
        view.choose(u.name, [qsTr("Remove and keep the files"), qsTr("Remove and delete the files")], -1, (i) => {
            const deleteItem = i === 1
            Qt.callLater(() => view.confirm(qsTr("Remove the user ") + u.name + "?"
                                              + (deleteItem ? qsTr("\nTheir home folder and all their files will be deleted.") : ""),
                                              qsTr("Remove"), () => Users.unregister(u.uid, deleteItem)))
        })
    }
    Connections {
        target: Users
        function onDone(ok, message) {
            if (ok && sectionItem.view.subscreenCount > 0) sectionItem.view.closeSubscreen()
            sectionItem.view.notify(message)
        }
    }

    Repeater {
        model: Users.list
        SettingRow {
            required property var modelData
            label: modelData.name + (modelData.name !== modelData.login ? "  (" + modelData.login + ")" : "")
            value: modelData.self ? qsTr("You") : modelData.admin ? qsTr("Administrator") : ""
            onConfirmed: sectionItem.actions(modelData)
        }
    }
    SettingRow {
        objectName: "row_addUser"
        label: qsTr("Add a user")
        note: Users.isAvailable ? qsTr("Each user has their own folder, profile and settings.")
                                  : qsTr("To create users here, install the accountsservice package.")
        isEnabled: Users.isAvailable
        onConfirmed: sectionItem.view.openSubscreen(label, newOne)
    }

    Component {
        id: newOne
        Column {
            id: page
            spacing: 14
            property bool admin: false
            property string error: ""
            function suggestLogin(n) {
                return n.normalize("NFD").replace(/[̀-ͯ]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "").slice(0, 32)
            }
            InputField {
                id: name
                width: parent.width
                label: qsTr("Name")
                max: 40
                question: qsTr("Enter the name.")
                onEdited: login.caption = page.suggestLogin(caption)
            }
            InputField {
                id: login
                width: parent.width
                label: qsTr("Login (used to sign in to the system)")
                max: 32
                question: qsTr("Enter the login.")
            }
            InputField {
                id: password
                width: parent.width
                label: qsTr("Password")
                password: true
                max: 64
            }
            InputField {
                id: confirms
                width: parent.width
                label: qsTr("Confirm the password")
                password: true
                max: 64
                question: qsTr("Enter the password again.")
            }
            SettingRow {
                rowStyle: "subscreen"
                label: qsTr("Administrator")
                value: page.admin ? qsTr("Yes") : qsTr("No")
                onConfirmed: page.admin = !page.admin
            }
            Text {
                visible: page.error !== ""
                width: parent.width
                text: page.error
                color: Theme.error
                font.pixelSize: 15
                wrapMode: Text.WordWrap
            }
            DialogButton {
                width: 280
                primary: true
                caption: Users.busy ? qsTr("Creating...") : qsTr("Create user")
                isEnabled: !Users.busy
                onConfirmed: {
                    if (!Users.validLogin(login.caption)) page.error = qsTr("The login must start with a letter and use only lowercase letters, numbers, - or _.")
                    else if (password.caption.length < 4) page.error = qsTr("The password must have at least 4 characters.")
                    else if (password.caption !== confirms.caption) page.error = qsTr("The passwords do not match.")
                    else { page.error = ""; Users.create(login.caption, name.caption, password.caption, page.admin) }
                }
            }
        }
    }
}
