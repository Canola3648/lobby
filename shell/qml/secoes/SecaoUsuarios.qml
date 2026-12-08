import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    Component.onCompleted: Usuarios.atualizar()

    function acoes(u) {
        if (u.eu) { tela.avisar("Este é o seu usuário. Para mudar apelido, ícone ou senha, use a Página do usuário."); return }
        tela.escolher(u.nome, ["Remover e manter os arquivos", "Remover e apagar os arquivos"], -1, (i) => {
            const apagar = i === 1
            Qt.callLater(() => tela.confirmar("Remover o usuário " + u.nome + "?"
                                              + (apagar ? "\nA pasta pessoal e todos os arquivos dele serão apagados." : ""),
                                              "Remover", () => Usuarios.remover(u.uid, apagar)))
        })
    }
    Connections {
        target: Usuarios
        function onConcluido(ok, mensagem) {
            if (ok && secao.tela.totalSubtelas > 0) secao.tela.fecharSubtela()
            secao.tela.avisar(mensagem)
        }
    }

    Repeater {
        model: Usuarios.lista
        LinhaConfiguracao {
            required property var modelData
            rotulo: modelData.nome + (modelData.nome !== modelData.login ? "  (" + modelData.login + ")" : "")
            valor: modelData.eu ? "Você" : modelData.administrador ? "Administrador" : ""
            onConfirmado: secao.acoes(modelData)
        }
    }
    LinhaConfiguracao {
        objectName: "linha_adicionarUsuario"
        rotulo: "Adicionar um usuário"
        nota: Usuarios.disponivel ? "Cada usuário tem a própria pasta, perfil e configurações."
                                  : "Para criar usuários aqui, instale o pacote accountsservice."
        habilitado: Usuarios.disponivel
        onConfirmado: secao.tela.abrirSubtela(rotulo, novo)
    }

    Component {
        id: novo
        Column {
            id: pagina
            spacing: 14
            property bool administrador: false
            property string erro: ""
            function sugerirLogin(n) {
                return n.normalize("NFD").replace(/[̀-ͯ]/g, "").toLowerCase().replace(/[^a-z0-9]+/g, "").slice(0, 32)
            }
            CampoTexto {
                id: nome
                width: parent.width
                rotulo: "Nome"
                maximo: 40
                pergunta: "Insira o nome."
                onEditado: login.texto = pagina.sugerirLogin(texto)
            }
            CampoTexto {
                id: login
                width: parent.width
                rotulo: "Login (usado para entrar no sistema)"
                maximo: 32
                pergunta: "Insira o login."
            }
            CampoTexto {
                id: senha
                width: parent.width
                rotulo: "Senha"
                senha: true
                maximo: 64
            }
            CampoTexto {
                id: confirma
                width: parent.width
                rotulo: "Confirme a senha"
                senha: true
                maximo: 64
                pergunta: "Insira a senha de novo."
            }
            LinhaConfiguracao {
                estilo: "subtela"
                rotulo: "Administrador"
                valor: pagina.administrador ? "Sim" : "Não"
                onConfirmado: pagina.administrador = !pagina.administrador
            }
            Text {
                visible: pagina.erro !== ""
                width: parent.width
                text: pagina.erro
                color: Theme.erro
                font.pixelSize: 15
                wrapMode: Text.WordWrap
            }
            BotaoDialogo {
                width: 280
                principal: true
                texto: Usuarios.ocupado ? "Criando..." : "Criar usuário"
                habilitado: !Usuarios.ocupado
                onConfirmado: {
                    if (!Usuarios.loginValido(login.texto)) pagina.erro = "O login deve começar com letra e ter só letras minúsculas, números, - ou _."
                    else if (senha.texto.length < 4) pagina.erro = "A senha precisa ter pelo menos 4 caracteres."
                    else if (senha.texto !== confirma.texto) pagina.erro = "As senhas não são iguais."
                    else { pagina.erro = ""; Usuarios.criar(login.texto, nome.texto, senha.texto, pagina.administrador) }
                }
            }
        }
    }
}
