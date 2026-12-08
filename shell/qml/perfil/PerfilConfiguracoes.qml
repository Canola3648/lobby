// Configurações de usuário: perfil, histórico de jogo, amigos e ajuda.
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property string semServico: "O Serviço online ainda não existe. Esta opção vai funcionar quando ele estiver disponível."

    function opcaoQuemVe(chave, titulo, opcoes) {
        tela.escolher(titulo, opcoes, Math.max(0, opcoes.indexOf(Configuracoes.valor(chave))),
                      (i) => Configuracoes.definir(chave, opcoes[i]))
    }

    TituloGrupo { texto: "Configurações de perfil" }
    LinhaConfiguracao {
        objectName: "linha_apelido"
        rotulo: "Apelido"; valor: Usuario.apelido
        onConfirmado: secao.tela.abrirSubtela(rotulo, editarApelido)
    }
    LinhaConfiguracao {
        objectName: "linha_editarIcone"
        rotulo: "Editar ícone"
        onConfirmado: secao.tela.abrirSubtela(rotulo, editarIcone)
    }
    LinhaConfiguracao {
        objectName: "linha_historico"
        rotulo: "Configurações do histórico de jogo"
        onConfirmado: secao.tela.abrirSubtela(rotulo, historico)
    }
    TituloGrupo { texto: "Configurações de amigos" }
    LinhaConfiguracao {
        objectName: "linha_amigos"
        rotulo: "Configurações de amigos"
        onConfirmado: secao.tela.abrirSubtela(rotulo, amigos)
    }
    LinhaConfiguracao { rotulo: "Gerenciar lista de usuários bloqueados"; onConfirmado: secao.tela.avisar("Nenhum usuário bloqueado.") }
    TituloGrupo { texto: "Galeria" }
    LinhaConfiguracao { rotulo: "Publicações em redes sociais"; onConfirmado: secao.tela.avisar(secao.semServico) }
    TituloGrupo { texto: "Ajuda ao usuário" }
    LinhaConfiguracao {
        rotulo: "Código para o serviço de atendimento"
        onConfirmado: secao.tela.avisar("Seu código: " + Usuario.idUsuario.replace(/^[A-Z]+-/, "") + "\nInforme este código se pedir ajuda.")
    }

    Component { id: editarApelido; EditarApelido { tela: secao.tela } }
    Component { id: editarIcone; SecaoAvatar { tela: secao.tela } }
    Component {
        id: historico
        Column {
            LinhaConfiguracao {
                estilo: "subtela"
                rotulo: "Quem pode ver o seu histórico de jogo?"
                valor: Configuracoes.valor("perfil/historicoVisivel", Configuracoes.revisao)
                onConfirmado: secao.opcaoQuemVe("perfil/historicoVisivel", rotulo,
                                                ["Todos os usuários", "Amigos", "Melhores amigos", "Nenhum"])
            }
            LinhaConfiguracao {
                objectName: "linha_apagarHistorico"
                estilo: "subtela"
                rotulo: "Apagar histórico de jogo"
                onConfirmado: secao.tela.confirmar("Apagar o histórico de jogo?\nO tempo de jogo de todos os softwares será apagado.",
                                                   "Apagar", () => Biblioteca.apagarHistorico())
            }
        }
    }
    Component {
        id: notificacoes
        Column {
            LinhaSimNao { estilo: "subtela"; rotulo: "Solicitações de amizade"; chave: "perfil/notifSolicitacoes" }
            LinhaSimNao { estilo: "subtela"; rotulo: "Usuários online"; chave: "perfil/notifOnline" }
            LinhaSimNao { estilo: "subtela"; rotulo: "Notificar quando amigos estiverem online"; chave: "notificacoes/amigos" }
            LinhaSimNao { estilo: "subtela"; rotulo: "Notificações de convites"; chave: "perfil/notifConvites" }
            LinhaSimNao { estilo: "subtela"; rotulo: "Notificações de conversa por voz"; chave: "perfil/notifVoz" }
        }
    }
    Component {
        id: amigos
        Column {
            Item {
                width: parent.width; height: 56
                Text {
                    x: 18; anchors.verticalCenter: parent.verticalCenter
                    text: "ID do usuário: " + Usuario.idUsuario
                    color: Theme.texto; font.pixelSize: 19
                }
            }
            LinhaConfiguracao {
                estilo: "subtela"
                rotulo: "Quem pode ver se você está online?"
                valor: Configuracoes.valor("perfil/onlineVisivel", Configuracoes.revisao)
                onConfirmado: secao.opcaoQuemVe("perfil/onlineVisivel", rotulo, ["Todos os amigos", "Melhores amigos", "Nenhum"])
            }
            LinhaSimNao { rotulo: "Receber solicitações de amizade"; chave: "perfil/receberSolicitacoes" }
            LinhaConfiguracao {
                estilo: "subtela"
                rotulo: "Configurações das notificações de amigos"
                onConfirmado: secao.tela.abrirSubtela("Notificações de amigos", notificacoes)
            }
            LinhaConfiguracao {
                objectName: "linha_novoId"
                estilo: "subtela"
                rotulo: "Emitir novo ID do usuário"
                onConfirmado: secao.tela.confirmar("Emitir um novo ID do usuário?\nO ID atual deixará de funcionar e não será possível receber outro ID por 30 dias.",
                                                   "Emitir", () => Usuario.emitirNovoId())
            }
        }
    }
}
