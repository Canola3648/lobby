// Adicionar amigo: as linhas do mockup. Ainda não há o Aspis Online.
import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    readonly property string semServico: "O Aspis Online ainda não existe. Esta opção vai funcionar quando ele estiver disponível."
    Repeater {
        model: ["Solicitações de amizade recebidas", "Procurar usuários próximos", "Procurar usuários com quem jogou",
                "Procurar por ID Aspis", "Solicitações de amizade enviadas"]
        LinhaConfiguracao {
            required property string modelData
            rotulo: modelData
            nota: modelData === "Procurar por ID Aspis" ? "Seu ID Aspis: " + Usuario.idAspis : ""
            onConfirmado: secao.tela.avisar(secao.semServico)
        }
    }
}
