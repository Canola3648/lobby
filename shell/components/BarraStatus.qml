// Hora, rede e bateria (topo direito da Home e da tela de bloqueio).
import QtQuick
import Lobby.Shell

Row {
    id: barra
    spacing: 18

    Text {
        objectName: "hora"
        anchors.verticalCenter: parent.verticalCenter
        text: EstadoSistema.hora
        color: Theme.texto
        font { pixelSize: 18; weight: Font.Medium }
    }

    Icone {
        objectName: "rede"
        anchors.verticalCenter: parent.verticalCenter
        width: 22; height: 18
        sourceSize: Qt.size(44, 36)
        source: {
            const base = "qrc:/lblaunch/icones/"
            if (EstadoSistema.rede === EstadoSistema.Cabo) return base + "cabo.svg"
            if (EstadoSistema.rede === EstadoSistema.SemRede) return base + "sem-rede.svg"
            const s = EstadoSistema.sinalWifi
            // Sinal 0 = desconhecido (leitura sem NetworkManager): mostra cheio.
            return base + (s === 0 || s >= 67 ? "wifi-3.svg" : s >= 34 ? "wifi-2.svg" : "wifi-1.svg")
        }
    }

    Row {
        objectName: "bateria"
        visible: EstadoSistema.bateriaPresente
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: EstadoSistema.bateria + "%"
            color: Theme.texto
            font { pixelSize: 18; weight: Font.Medium }
        }
        Item {
            anchors.verticalCenter: parent.verticalCenter
            width: 30; height: 16
            Rectangle {
                x: 1; y: 1; width: 25; height: 14; radius: 3
                color: "transparent"
                border { color: Theme.texto; width: 2 }
            }
            Rectangle {
                x: 4; y: 4; height: 8; radius: 1
                width: Math.max(1, Math.round(19 * EstadoSistema.bateria / 100))
                color: EstadoSistema.bateria <= 15 && !EstadoSistema.carregando ? "#FF6B5E" : Theme.texto
            }
            Rectangle { x: 27; y: 5; width: 2.5; height: 6; radius: 1; color: Theme.texto }
        }
    }
}
