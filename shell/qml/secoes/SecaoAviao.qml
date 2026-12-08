import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property bool aviao: Configuracoes.valor("aviao", Configuracoes.revisao)

    LinhaConfiguracao {
        objectName: "linha_aviao"
        rotulo: "Modo avião"
        valor: secao.aviao ? "Sim" : "Não"
        nota: "Todas as comunicações sem fio, como Wi-Fi e Bluetooth, serão desativadas."
        onConfirmado: {
            const ligar = !secao.aviao
            Configuracoes.definir("aviao", ligar)
            Redes.ligarWifi(!ligar)
            Bluetooth.ligar(!ligar)
        }
    }
    TituloGrupo {
        visible: secao.aviao && (Redes.wifiDisponivel || Bluetooth.disponivel)
        texto: "Durante o modo avião"
    }
    LinhaConfiguracao {
        visible: secao.aviao && Redes.wifiDisponivel
        rotulo: "Wi-Fi"
        valor: Redes.wifiLigado ? "Sim" : "Não"
        onConfirmado: Redes.ligarWifi(!Redes.wifiLigado)
    }
    LinhaConfiguracao {
        visible: secao.aviao && Bluetooth.disponivel
        rotulo: "Bluetooth"
        valor: Bluetooth.ligado ? "Sim" : "Não"
        onConfirmado: Bluetooth.ligar(!Bluetooth.ligado)
    }
}
