import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    readonly property string conexao: EstadoSistema.rede === EstadoSistema.Cabo ? "Cabo"
                                    : EstadoSistema.rede === EstadoSistema.Wifi ? "Rede Wi-Fi" : "Sem conexão"

    LinhaConfiguracao {
        objectName: "linha_configInternet"
        rotulo: "Configurações de internet"
        onConfirmado: secao.tela.avisar("A lista de redes Wi-Fi chega na próxima etapa.")
    }
    LinhaConfiguracao {
        objectName: "linha_testar"
        rotulo: "Testar conexão"
        valor: Internet.testando ? "Testando..." : ""
        onConfirmado: Internet.testarConexao()
    }
    Connections {
        target: Internet
        function onTesteConcluido(ok, mensagem) { secao.tela.avisar(mensagem) }
    }
    TituloGrupo { texto: "Estado da conexão" }
    LinhaInformacao { objectName: "info_conexao"; rotulo: "Conexão"; valor: secao.conexao }
    LinhaInformacao {
        visible: EstadoSistema.rede === EstadoSistema.Wifi
        rotulo: "Rede sem fio"; valor: EstadoSistema.nomeRede
    }
    LinhaInformacao { visible: Internet.enderecoIp !== ""; rotulo: "Endereço IP"; valor: Internet.enderecoIp }
    LinhaInformacao { visible: Internet.gateway !== ""; rotulo: "Gateway"; valor: Internet.gateway }
    LinhaInformacao { visible: Internet.enderecoMac !== ""; rotulo: "Endereço MAC"; valor: Internet.enderecoMac }
}
