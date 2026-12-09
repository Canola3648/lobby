// Página do usuário (mockup: tela dividida, como as Configurações). Perfil,
// histórico de jogo e as seções de amigos, que ficam prontas para quando
// existir o Serviço online.
import QtQuick
import Lobby.Shell

TelaConfiguracoes {
    objectName: "telaUsuario"
    titulo: "Página de " + Usuario.apelido
    comAvatar: true
    prefixo: "perfil/Perfil"
    secoes: [
        { id: "perfil", nome: "Perfil" },
        { id: "amigos", nome: "Lista de amigos" },
        { id: "conversas", nome: "Conversas" },
        { id: "populares", nome: "Populares" },
        { id: "convites", nome: "Convites para jogar online" },
        { id: "sugestoes", nome: "Sugestões de amizade" },
        { id: "adicionar", nome: "Adicionar amigo" },
        { id: "configuracoes", nome: "Configurações de usuário" }
    ]
    divisorias: [0, 6]
}
