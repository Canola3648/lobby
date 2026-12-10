import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    Component.onCompleted: { Audio.refresh(); System.refresh() }

    readonly property var keyboards: [
        { name: qsTr("Portuguese (Brazil, ABNT2)"), id: "br" },
        { name: qsTr("Portuguese (Portugal)"), id: "pt" },
        { name: qsTr("English (US)"), id: "us" },
        { name: qsTr("English (UK)"), id: "gb" },
        { name: qsTr("Spanish"), id: "es" },
        { name: qsTr("French"), id: "fr" },
        { name: qsTr("German"), id: "from" }
    ]
    function keyboardName(id) {
        const t = keyboards.find(t => t.id === id)
        return t ? t.name : id
    }
    // Time zone in two steps: region and then city.
    function chooseTimezone() {
        const all = System.timezones()
        const regions = [...new Set(all.map(f => f.split("/")[0]))].sort()
        const names = { "Africa": qsTr("Africa"), "America": qsTr("America"), "Antarctica": qsTr("Antarctica"), "Asia": qsTr("Asia"),
                        "Atlantic": qsTr("Atlantic"), "Australia": qsTr("Australia"), "Europe": qsTr("Europe"), "Indian": qsTr("Indian"), "Pacific": qsTr("Pacific") }
        view.choose(qsTr("Region"), regions.map(r => names[r] ?? r), Math.max(0, regions.indexOf(System.timezone.split("/")[0])), (i) => {
            const timezones = all.filter(f => f.startsWith(regions[i] + "/"))
            Qt.callLater(() => view.choose(qsTr("Time zone"), timezones.map(f => System.readable(f)), timezones.indexOf(System.timezone),
                                             (j) => System.setTimezone(timezones[j])))
        })
    }

    Connections {
        target: System
        function onDone(ok, message) { sectionItem.view.notify(message) }
    }

    InfoRow { objectName: "info_version"; label: qsTr("Lobby version"); value: Settings.version }
    SettingRow {
        objectName: "row_deviceNickname"
        label: qsTr("Device nickname")
        value: System.deviceNickname
        note: qsTr("Name other devices see on the network.")
        onConfirmed: sectionItem.view.openSubscreen(label, nickname)
    }
    InfoRow { label: qsTr("Language"); value: SystemState.language }
    SettingRow {
        objectName: "row_dateTime"
        label: qsTr("Date and time")
        value: System.readableTimezone
        onConfirmed: sectionItem.view.openSubscreen(label, dateTime)
    }
    SettingRow {
        objectName: "row_keyboard"
        label: qsTr("USB keyboard")
        value: sectionItem.keyboardName(System.keyboard)
        onConfirmed: sectionItem.view.choose(label, sectionItem.keyboards.map(t => t.name),
                                          sectionItem.keyboards.findIndex(t => t.id === System.keyboard),
                                          (i) => System.setKeyboard(sectionItem.keyboards[i].id))
    }
    GroupTitle { visible: Audio.isAvailable; caption: qsTr("Sound") }
    SliderRow {
        objectName: "row_volume"
        visible: Audio.isAvailable
        label: Audio.mute ? qsTr("Volume (muted)") : "Volume"
        value: Audio.volume
        onChange: (v) => Audio.setVolume(v)
    }
    SettingRow {
        visible: Audio.isAvailable
        label: qsTr("Muted")
        value: Audio.mute ? qsTr("Yes") : qsTr("No")
        onConfirmed: Audio.setMute(!Audio.mute)
    }
    SettingRow {
        visible: Audio.isAvailable && Audio.outputs.length > 1
        label: qsTr("Audio output")
        value: Audio.currentOutput >= 0 ? Audio.outputs[Audio.currentOutput].name : ""
        onConfirmed: sectionItem.view.choose(label, Audio.outputs.map(s => s.name), Audio.currentOutput, (i) => Audio.chooseOutput(i))
    }
    YesNoRow {
        visible: SystemState.batteryPresent
        label: qsTr("Battery (%)")
        key: "system/batteryPercent"
    }
    GroupTitle { caption: qsTr("Restore") }
    SettingRow {
        objectName: "row_restore"
        label: qsTr("Restore settings")
        note: qsTr("Resets theme, lock, sleep mode, notifications and controllers to the defaults. Your profile stays the same.")
        onConfirmed: sectionItem.view.confirm(qsTr("Lobby's settings will go back to the defaults.\nYour profile will not change."),
                                           qsTr("Restore"), () => Settings.restoreDefaults())
    }

    Component {
        id: nickname
        Column {
            spacing: 18
            InputField {
                id: nicknameField
                width: parent.width
                label: qsTr("Device nickname")
                caption: System.deviceNickname
                max: 40
                question: qsTr("Enter the device nickname.")
            }
            DialogButton {
                width: 280
                primary: true
                caption: System.busy ? qsTr("Saving...") : qsTr("Save")
                isEnabled: !System.busy && nicknameField.caption.trim() !== ""
                onConfirmed: System.setNickname(nicknameField.caption)
            }
        }
    }

    Component {
        id: dateTime
        Column {
            id: page
            // Manual adjustment values (start at the current time).
            property date now: new Date()
            property int day: now.getDate()
            property int month: now.getMonth() + 1
            property int year: now.getFullYear()
            property int time: now.getHours()
            property int minute: now.getMinutes()
            function daysInMonth() { return new Date(year, month, 0).getDate() }
            function two(n) { return (n < 10 ? "0" : "") + n }
            function spin(v, d, min, max) { return v + d > max ? min : v + d < min ? max : v + d }

            SettingRow {
                objectName: "row_automaticTime"
                rowStyle: "subscreen"
                label: qsTr("Set from the internet")
                value: System.automaticTime ? qsTr("Yes") : qsTr("No")
                isEnabled: !System.busy
                onConfirmed: System.setAutomaticTime(!System.automaticTime)
            }
            SettingRow {
                objectName: "row_timezone"
                rowStyle: "subscreen"
                label: qsTr("Time zone")
                value: System.readableTimezone
                isEnabled: !System.busy
                onConfirmed: sectionItem.chooseTimezone()
            }
            GroupTitle { visible: !System.automaticTime; caption: qsTr("Date and time") }
            AdjustmentRow {
                visible: !System.automaticTime
                label: qsTr("Day"); value: page.two(page.day)
                onAdjust: (d) => page.day = page.spin(page.day, d, 1, page.daysInMonth())
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: qsTr("Month"); value: page.two(page.month)
                onAdjust: (d) => { page.month = page.spin(page.month, d, 1, 12); page.day = Math.min(page.day, page.daysInMonth()) }
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: qsTr("Year"); value: page.year
                onAdjust: (d) => page.year = Math.max(2024, Math.min(2099, page.year + d))
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: qsTr("Hour"); value: page.two(page.time)
                onAdjust: (d) => page.time = page.spin(page.time, d, 0, 23)
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: qsTr("Minute"); value: page.two(page.minute)
                onAdjust: (d) => page.minute = page.spin(page.minute, d, 0, 59)
            }
            Item { visible: !System.automaticTime; width: 1; height: 16 }
            DialogButton {
                visible: !System.automaticTime
                width: 280
                primary: true
                caption: System.busy ? qsTr("Saving...") : qsTr("Apply date and time")
                isEnabled: !System.busy
                onConfirmed: System.setDateTime(page.year, page.month, page.day, page.time, page.minute)
            }
        }
    }
}
