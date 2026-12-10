import QtQuick
import Lobby.Shell

Column {
    id: sectionItem
    property var view
    Component.onCompleted: { Audio.refresh(); System.refresh() }

    readonly property var keyboards: [
        { name: "Português (Brasil, ABNT2)", id: "br" },
        { name: "Português (Portugal)", id: "pt" },
        { name: "Inglês (EUA)", id: "us" },
        { name: "Inglês (Reino Unido)", id: "gb" },
        { name: "Espanhol", id: "es" },
        { name: "Francês", id: "fr" },
        { name: "Alemão", id: "from" }
    ]
    function keyboardName(id) {
        const t = keyboards.find(t => t.id === id)
        return t ? t.name : id
    }
    // Fuso em dois passos: região e depois cidade.
    function chooseTimezone() {
        const all = System.timezones()
        const regions = [...new Set(all.map(f => f.split("/")[0]))].sort()
        const names = { "Africa": "África", "America": "América", "Antarctica": "Antártida", "Asia": "Ásia",
                        "Atlantic": "Atlântico", "Australia": "Austrália", "Europe": "Europa", "Indian": "Índico", "Pacific": "Pacífico" }
        view.choose("Região", regions.map(r => names[r] ?? r), Math.max(0, regions.indexOf(System.timezone.split("/")[0])), (i) => {
            const timezones = all.filter(f => f.startsWith(regions[i] + "/"))
            Qt.callLater(() => view.choose("Fuso horário", timezones.map(f => System.readable(f)), timezones.indexOf(System.timezone),
                                             (j) => System.setTimezone(timezones[j])))
        })
    }

    Connections {
        target: System
        function onDone(ok, message) { sectionItem.view.notify(message) }
    }

    InfoRow { objectName: "info_version"; label: "Versão do Lobby"; value: Settings.version }
    SettingRow {
        objectName: "row_deviceNickname"
        label: "Apelido do aparelho"
        value: System.deviceNickname
        note: "Nome que outros aparelhos veem na rede."
        onConfirmed: sectionItem.view.openSubscreen(label, nickname)
    }
    InfoRow { label: "Idioma"; value: SystemState.language }
    SettingRow {
        objectName: "row_dateTime"
        label: "Data e hora"
        value: System.readableTimezone
        onConfirmed: sectionItem.view.openSubscreen(label, dateTime)
    }
    SettingRow {
        objectName: "row_keyboard"
        label: "Teclado USB"
        value: sectionItem.keyboardName(System.keyboard)
        onConfirmed: sectionItem.view.choose(label, sectionItem.keyboards.map(t => t.name),
                                          sectionItem.keyboards.findIndex(t => t.id === System.keyboard),
                                          (i) => System.setKeyboard(sectionItem.keyboards[i].id))
    }
    GroupTitle { visible: Audio.isAvailable; caption: "Som" }
    SliderRow {
        objectName: "row_volume"
        visible: Audio.isAvailable
        label: Audio.mute ? "Volume (sem som)" : "Volume"
        value: Audio.volume
        onChange: (v) => Audio.setVolume(v)
    }
    SettingRow {
        visible: Audio.isAvailable
        label: "Sem som"
        value: Audio.mute ? "Sim" : "Não"
        onConfirmed: Audio.setMute(!Audio.mute)
    }
    SettingRow {
        visible: Audio.isAvailable && Audio.outputs.length > 1
        label: "Saída de áudio"
        value: Audio.currentOutput >= 0 ? Audio.outputs[Audio.currentOutput].name : ""
        onConfirmed: sectionItem.view.choose(label, Audio.outputs.map(s => s.name), Audio.currentOutput, (i) => Audio.chooseOutput(i))
    }
    YesNoRow {
        visible: SystemState.batteryPresent
        label: "Bateria (%)"
        key: "system/batteryPercent"
    }
    GroupTitle { caption: "Restaurar" }
    SettingRow {
        objectName: "row_restore"
        label: "Restaurar as configurações"
        note: "Volta tema, bloqueio, modo repouso, notificações e controles ao padrão. Seu perfil continua igual."
        onConfirmed: sectionItem.view.confirm("As configurações do Lobby voltarão ao padrão.\nSeu perfil não será alterado.",
                                           "Restaurar", () => Settings.restoreDefaults())
    }

    Component {
        id: nickname
        Column {
            spacing: 18
            InputField {
                id: nicknameField
                width: parent.width
                label: "Apelido do aparelho"
                caption: System.deviceNickname
                max: 40
                question: "Insira o apelido do aparelho."
            }
            DialogButton {
                width: 280
                primary: true
                caption: System.busy ? "Salvando..." : "Salvar"
                isEnabled: !System.busy && nicknameField.caption.trim() !== ""
                onConfirmed: System.setNickname(nicknameField.caption)
            }
        }
    }

    Component {
        id: dateTime
        Column {
            id: page
            // Valores do ajuste manual (começam na hora atual).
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
                label: "Acertar pela internet"
                value: System.automaticTime ? "Sim" : "Não"
                isEnabled: !System.busy
                onConfirmed: System.setAutomaticTime(!System.automaticTime)
            }
            SettingRow {
                objectName: "row_timezone"
                rowStyle: "subscreen"
                label: "Fuso horário"
                value: System.readableTimezone
                isEnabled: !System.busy
                onConfirmed: sectionItem.chooseTimezone()
            }
            GroupTitle { visible: !System.automaticTime; caption: "Data e hora" }
            AdjustmentRow {
                visible: !System.automaticTime
                label: "Dia"; value: page.two(page.day)
                onAdjust: (d) => page.day = page.spin(page.day, d, 1, page.daysInMonth())
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: "Mês"; value: page.two(page.month)
                onAdjust: (d) => { page.month = page.spin(page.month, d, 1, 12); page.day = Math.min(page.day, page.daysInMonth()) }
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: "Ano"; value: page.year
                onAdjust: (d) => page.year = Math.max(2024, Math.min(2099, page.year + d))
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: "Hora"; value: page.two(page.time)
                onAdjust: (d) => page.time = page.spin(page.time, d, 0, 23)
            }
            AdjustmentRow {
                visible: !System.automaticTime
                label: "Minuto"; value: page.two(page.minute)
                onAdjust: (d) => page.minute = page.spin(page.minute, d, 0, 59)
            }
            Item { visible: !System.automaticTime; width: 1; height: 16 }
            DialogButton {
                visible: !System.automaticTime
                width: 280
                primary: true
                caption: System.busy ? "Salvando..." : "Aplicar data e hora"
                isEnabled: !System.busy
                onConfirmed: System.setDateTime(page.year, page.month, page.day, page.time, page.minute)
            }
        }
    }
}
