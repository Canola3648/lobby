// Confirmation dialog (mockup: "Issue new ID", "Delete history"). With an empty
// OK text it becomes a one-button notice (OK). With "image" (a game icon), the
// icon goes on the left with the avatar in the corner and the text on the
// right, left aligned (e.g. "Close the software?").
import QtQuick
import Lobby.Shell

Rectangle {
    id: dialog
    objectName: "confirmationDialog"
    anchors.fill: parent
    color: Theme.veil

    property string caption: ""
    property string okText: ""
    property string cancelText: qsTr("Cancel")
    property string subtitle: ""
    property string image: ""
    property color imageColor: "transparent"
    readonly property bool withImage: image !== "" || imageColor.a > 0
    // Start on the confirm button (close game), not on Cancel.
    property bool focusOnOk: false
    readonly property bool noticeOnly: okText === ""
    signal ok()
    signal cancel()

    property QtObject previousScope: null
    property FocusableArea previousSelection: null
    Component.onCompleted: {
        previousScope = FocusEngine.scope
        previousSelection = FocusEngine.current
        FocusEngine.scope = card
        // Only if it is still open (the same button may close it first).
        Qt.callLater(() => { if (FocusEngine.scope === card) FocusEngine.select(defaultButton) })
    }
    Component.onDestruction: {
        FocusEngine.scope = previousScope
        if (previousSelection) FocusEngine.select(previousSelection)
    }
    Connections {
        target: Input
        enabled: !Input.cardOpen
        function onActionFired(action) { if (action === Input.Back) dialog.cancel() }
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true }

    Rectangle {
        id: card
        anchors.centerIn: parent
        width: dialog.withImage ? 770 : 560
        height: column.height
        color: Theme.card
        Column {
            id: column
            width: parent.width
            Item {
                width: parent.width; height: dialog.withImage ? 270 : Math.max(140, message.height + 64)
                // Game icon with the avatar of who is using it.
                Rectangle {
                    id: imageFrame
                    visible: dialog.withImage
                    x: 60; anchors.verticalCenter: parent.verticalCenter
                    width: 170; height: 170
                    color: dialog.imageColor
                    Image {
                        anchors.centerIn: parent
                        width: 120; height: 120
                        sourceSize: Qt.size(240, 240)
                        fillMode: Image.PreserveAspectFit
                        source: dialog.image
                    }
                    Avatar {
                        anchors { horizontalCenter: parent.horizontalCenter; bottom: parent.bottom; bottomMargin: -14 }
                        size: 48
                        border { color: Theme.card; width: 3 }
                    }
                }
                Column {
                    x: dialog.withImage ? imageFrame.x + imageFrame.width + 70 : 32
                    width: dialog.withImage ? parent.width - x - 48 : parent.width - 64
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8
                    Text {
                        id: message
                        objectName: "message"
                        width: parent.width
                        text: dialog.caption
                        color: Theme.text
                        font.pixelSize: dialog.withImage ? 21 : 18
                        lineHeight: 1.15
                        horizontalAlignment: dialog.withImage ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                    Text {
                        objectName: "subtitle"
                        visible: dialog.subtitle !== ""
                        width: parent.width
                        text: dialog.subtitle
                        color: Theme.softText
                        font.pixelSize: 16
                        horizontalAlignment: dialog.withImage ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                }
            }
            Rectangle { width: parent.width; height: 1; color: Theme.divider }
            Row {
                width: parent.width; height: dialog.withImage ? 72 : 62
                DialogButton {
                    id: cancelButton
                    objectName: "cancelButton"
                    visible: !dialog.noticeOnly
                    width: parent.width / 2
                    caption: dialog.cancelText
                    onConfirmed: dialog.cancel()
                }
                DialogButton {
                    id: okButton
                    objectName: "okButton"
                    width: dialog.noticeOnly ? parent.width : parent.width / 2
                    caption: dialog.noticeOnly ? "OK" : dialog.okText
                    onConfirmed: dialog.noticeOnly ? dialog.cancel() : dialog.ok()
                }
            }
        }
    }
    // Confirmations start on Cancel, as in the mockup; notices on OK.
    readonly property FocusableArea defaultButton: noticeOnly || focusOnOk ? okButton : cancelButton

    component DialogButton: FocusableArea {
        id: b
        property string caption: ""
        height: parent.height
        Rectangle {
            anchors.fill: parent
            color: b.selected ? Theme.selected : "transparent"
            border { color: b.selected ? Theme.accent : "transparent"; width: 3 }
        }
        Text { anchors.centerIn: parent; text: b.caption; color: Theme.accent; font.pixelSize: dialog.withImage ? 21 : 18 }
    }
}
