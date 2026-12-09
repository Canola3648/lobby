// Adicionar amigo (Serviço online, TermChat). Sem servidor não há busca: os
// amigos trocam o ID completo (tc1:...). Pelo controle, o jeito fácil é por
// arquivo: "Salvar o meu ID em Downloads" e "Adicionar de um arquivo".
import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    readonly property bool aberto: Social.estado !== "semServico" && Social.estado !== "trancado"
    readonly property var recebidos: Social.pedidos.filter(p => p.estado === "pending_in")
    readonly property var enviados: Social.pedidos.filter(p => p.estado === "pending_out")
    readonly property string emBreve: "Ainda não disponível. Por enquanto, troque o ID com o amigo (por arquivo ou digitando)."

    SemOnline { visible: !secao.aberto }

    Column {
        width: parent.width
        visible: secao.aberto
        LinhaConfiguracao {
            objectName: "linhaRecebidas"
            rotulo: "Solicitações de amizade recebidas"
            valor: secao.recebidos.length > 0 ? String(secao.recebidos.length) : ""
            onConfirmado: secao.recebidos.length > 0 ? secao.tela.abrirSubtela(rotulo, recebidas)
                                                     : secao.tela.avisar("Nenhuma solicitação recebida.")
        }
        LinhaConfiguracao {
            objectName: "linhaMeuId"
            rotulo: "Salvar o meu ID em Downloads"
            nota: Social.meuId !== "" ? "Seu ID: " + Social.meuId.slice(0, 24) + "..."
                                      : "O ID aparece quando a conexão com a rede Tor terminar."
            onConfirmado: {
                const arquivo = Social.exportarMeuId()
                secao.tela.avisar(arquivo !== "" ? "Salvo em Downloads:\n" + arquivo.split("/").pop() + "\n\nMande este arquivo para o seu amigo. Ele escolhe \"Adicionar de um arquivo\"."
                                                 : "O seu ID ainda não está pronto. Espere ficar Online.")
            }
        }
        LinhaConfiguracao {
            objectName: "linhaDeArquivo"
            rotulo: "Adicionar de um arquivo em Downloads"
            onConfirmado: {
                const ids = Social.idsNosDownloads()
                if (ids.length === 0) {
                    secao.tela.avisar("Nenhum arquivo com ID na pasta Downloads.\nPeça ao seu amigo o arquivo \"ID do Lobby\" e coloque em Downloads.")
                    return
                }
                secao.tela.escolher("Adicionar de um arquivo", ids.map(i => i.nome + "  (" + i.arquivo + ")"), -1, (i) => {
                    Social.adicionar(ids[i].id, ids[i].nome)
                    secao.tela.avisar("Solicitação de amizade enviada para " + ids[i].nome + ".")
                })
            }
        }
        LinhaConfiguracao {
            objectName: "linhaPorId"
            rotulo: "Adicionar digitando o ID"
            onConfirmado: secao.tela.abrirSubtela(rotulo, porId)
        }
        LinhaConfiguracao { rotulo: "Procurar usuários próximos"; onConfirmado: secao.tela.avisar(secao.emBreve) }
        LinhaConfiguracao {
            objectName: "linhaEnviadas"
            rotulo: "Solicitações de amizade enviadas"
            valor: secao.enviados.length > 0 ? String(secao.enviados.length) : ""
            onConfirmado: secao.enviados.length > 0 ? secao.tela.abrirSubtela(rotulo, enviadas)
                                                    : secao.tela.avisar("Nenhuma solicitação enviada.")
        }
    }

    // Recebidas: A escolhe aceitar ou recusar.
    Component {
        id: recebidas
        Column {
            Repeater {
                model: secao.recebidos
                LinhaAmigo {
                    required property var modelData
                    amigo: modelData
                    detalhe: "Quer ser seu amigo"
                    onConfirmado: secao.tela.escolher(modelData.nome, ["Aceitar", "Recusar"], 0, (i) => {
                        if (i === 0) Social.aceitar(modelData.id); else Social.recusar(modelData.id)
                        if (secao.recebidos.length <= 1) secao.tela.fecharSubtela()
                    })
                }
            }
        }
    }
    // Enviadas: A cancela.
    Component {
        id: enviadas
        Column {
            Repeater {
                model: secao.enviados
                LinhaAmigo {
                    required property var modelData
                    amigo: modelData
                    detalhe: "Esperando resposta"
                    onConfirmado: secao.tela.confirmar("Cancelar a solicitação para " + modelData.nome + "?", "Cancelar solicitação", () => {
                        Social.remover(modelData.id)
                        if (secao.enviados.length <= 1) secao.tela.fecharSubtela()
                    })
                }
            }
        }
    }
    // Digitar o ID (teclado físico ou da tela) e o nome do amigo.
    Component {
        id: porId
        Column {
            id: pagina
            spacing: 18
            CampoTexto {
                id: campoId
                objectName: "campoIdAmigo"
                width: parent.width
                rotulo: "ID do amigo (começa com tc1:)"
                maximo: 140
                pergunta: "Insira o ID do amigo."
            }
            CampoTexto {
                id: campoNome
                objectName: "campoNomeAmigo"
                width: parent.width
                rotulo: "Nome do amigo"
                maximo: 32
                pergunta: "Insira o nome do amigo."
            }
            Text {
                visible: campoId.texto !== "" && Social.extrairId(campoId.texto) === ""
                text: "Este ID não parece certo. Ele começa com tc1: e tem cerca de 113 letras e números."
                color: Theme.erro
                font.pixelSize: 14
            }
            BotaoDialogo {
                objectName: "enviarSolicitacao"
                width: 320
                principal: true
                texto: "Enviar solicitação"
                habilitado: Social.extrairId(campoId.texto) !== "" && campoNome.texto.trim() !== ""
                onConfirmado: {
                    Social.adicionar(Social.extrairId(campoId.texto), campoNome.texto.trim())
                    secao.tela.fecharSubtela()
                    secao.tela.avisar("Solicitação de amizade enviada para " + campoNome.texto.trim() + ".")
                }
            }
        }
    }
}
