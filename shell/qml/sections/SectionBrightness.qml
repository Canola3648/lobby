import QtQuick
import Lobby.Shell

Column {
    property var view
    SliderRow {
        objectName: "row_brightness"
        label: qsTr("Brightness")
        value: Brightness.value
        note: Brightness.bySoftware
              ? qsTr("This monitor doesn't let the system change its backlight: Lobby darkens the image instead. For more brightness than that, use the monitor's buttons.")
              : qsTr("Use left and right on the directional buttons to adjust.")
        onChange: (v) => Brightness.set(v)
    }
}
