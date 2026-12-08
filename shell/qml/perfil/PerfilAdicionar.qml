// Adicionar amigo: as linhas do mockup. Ainda não há o Serviço online.
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property string semServico: "O Serviço online ainda não existe. Esta opção vai funcionar quando ele estiver disponível."
    Repeater {
        model: ["Solicitações de amizade recebidas", "Procurar usuários próximos", "Procurar usuários com quem jogou",
                "Procurar por ID do usuário", "Solicitações de amizade enviadas"]
        LinhaConfiguracao {
            required property string modelData
            rotulo: modelData
            nota: modelData === "Procurar por ID do usuário" ? "Seu ID do usuário: " + Usuario.idUsuario : ""
            onConfirmado: secao.tela.avisar(secao.semServico)
        }
    }
}
