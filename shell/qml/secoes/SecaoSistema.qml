import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    Component.onCompleted: { Audio.atualizar(); Sistema.atualizar() }

    readonly property var teclados: [
        { nome: "Português (Brasil, ABNT2)", id: "br" },
        { nome: "Português (Portugal)", id: "pt" },
        { nome: "Inglês (EUA)", id: "us" },
        { nome: "Inglês (Reino Unido)", id: "gb" },
        { nome: "Espanhol", id: "es" },
        { nome: "Francês", id: "fr" },
        { nome: "Alemão", id: "de" }
    ]
    function nomeTeclado(id) {
        const t = teclados.find(t => t.id === id)
        return t ? t.nome : id
    }
    // Fuso em dois passos: região e depois cidade.
    function escolherFuso() {
        const todos = Sistema.fusos()
        const regioes = [...new Set(todos.map(f => f.split("/")[0]))].sort()
        const nomes = { "Africa": "África", "America": "América", "Antarctica": "Antártida", "Asia": "Ásia",
                        "Atlantic": "Atlântico", "Australia": "Austrália", "Europe": "Europa", "Indian": "Índico", "Pacific": "Pacífico" }
        tela.escolher("Região", regioes.map(r => nomes[r] ?? r), Math.max(0, regioes.indexOf(Sistema.fuso.split("/")[0])), (i) => {
            const fusos = todos.filter(f => f.startsWith(regioes[i] + "/"))
            Qt.callLater(() => tela.escolher("Fuso horário", fusos.map(f => Sistema.legivel(f)), fusos.indexOf(Sistema.fuso),
                                             (j) => Sistema.definirFuso(fusos[j])))
        })
    }

    Connections {
        target: Sistema
        function onConcluido(ok, mensagem) { secao.tela.avisar(mensagem) }
    }

    LinhaInformacao { objectName: "info_versao"; rotulo: "Versão do Lobby"; valor: Configuracoes.versao }
    LinhaConfiguracao {
        objectName: "linha_apelidoAparelho"
        rotulo: "Apelido do aparelho"
        valor: Sistema.apelidoAparelho
        nota: "Nome que outros aparelhos veem na rede."
        onConfirmado: secao.tela.abrirSubtela(rotulo, apelido)
    }
    LinhaInformacao { rotulo: "Idioma"; valor: EstadoSistema.idioma }
    LinhaConfiguracao {
        objectName: "linha_dataHora"
        rotulo: "Data e hora"
        valor: Sistema.fusoLegivel
        onConfirmado: secao.tela.abrirSubtela(rotulo, dataHora)
    }
    LinhaConfiguracao {
        objectName: "linha_teclado"
        rotulo: "Teclado USB"
        valor: secao.nomeTeclado(Sistema.teclado)
        onConfirmado: secao.tela.escolher(rotulo, secao.teclados.map(t => t.nome),
                                          secao.teclados.findIndex(t => t.id === Sistema.teclado),
                                          (i) => Sistema.definirTeclado(secao.teclados[i].id))
    }
    TituloGrupo { visible: Audio.disponivel; texto: "Som" }
    LinhaDeslizante {
        objectName: "linha_volume"
        visible: Audio.disponivel
        rotulo: Audio.mudo ? "Volume (sem som)" : "Volume"
        valor: Audio.volume
        onMudar: (v) => Audio.definirVolume(v)
    }
    LinhaConfiguracao {
        visible: Audio.disponivel
        rotulo: "Sem som"
        valor: Audio.mudo ? "Sim" : "Não"
        onConfirmado: Audio.definirMudo(!Audio.mudo)
    }
    LinhaConfiguracao {
        visible: Audio.disponivel && Audio.saidas.length > 1
        rotulo: "Saída de áudio"
        valor: Audio.saidaAtual >= 0 ? Audio.saidas[Audio.saidaAtual].nome : ""
        onConfirmado: secao.tela.escolher(rotulo, Audio.saidas.map(s => s.nome), Audio.saidaAtual, (i) => Audio.escolherSaida(i))
    }
    LinhaSimNao {
        visible: EstadoSistema.bateriaPresente
        rotulo: "Bateria (%)"
        chave: "sistema/bateriaPorcentagem"
    }
    TituloGrupo { texto: "Restaurar" }
    LinhaConfiguracao {
        objectName: "linha_restaurar"
        rotulo: "Restaurar as configurações"
        nota: "Volta tema, bloqueio, modo repouso, notificações e controles ao padrão. Seu perfil continua igual."
        onConfirmado: secao.tela.confirmar("As configurações do Lobby voltarão ao padrão.\nSeu perfil não será alterado.",
                                           "Restaurar", () => Configuracoes.restaurarPadroes())
    }

    Component {
        id: apelido
        Column {
            spacing: 18
            CampoTexto {
                id: campoApelido
                width: parent.width
                rotulo: "Apelido do aparelho"
                texto: Sistema.apelidoAparelho
                maximo: 40
                pergunta: "Insira o apelido do aparelho."
            }
            BotaoDialogo {
                width: 280
                principal: true
                texto: Sistema.ocupado ? "Salvando..." : "Salvar"
                habilitado: !Sistema.ocupado && campoApelido.texto.trim() !== ""
                onConfirmado: Sistema.definirApelido(campoApelido.texto)
            }
        }
    }

    Component {
        id: dataHora
        Column {
            id: pagina
            // Valores do ajuste manual (começam na hora atual).
            property date agora: new Date()
            property int dia: agora.getDate()
            property int mes: agora.getMonth() + 1
            property int ano: agora.getFullYear()
            property int hora: agora.getHours()
            property int minuto: agora.getMinutes()
            function diasNoMes() { return new Date(ano, mes, 0).getDate() }
            function dois(n) { return (n < 10 ? "0" : "") + n }
            function girar(v, d, min, max) { return v + d > max ? min : v + d < min ? max : v + d }

            LinhaConfiguracao {
                objectName: "linha_horaAutomatica"
                estilo: "subtela"
                rotulo: "Acertar pela internet"
                valor: Sistema.horaAutomatica ? "Sim" : "Não"
                habilitado: !Sistema.ocupado
                onConfirmado: Sistema.definirHoraAutomatica(!Sistema.horaAutomatica)
            }
            LinhaConfiguracao {
                objectName: "linha_fuso"
                estilo: "subtela"
                rotulo: "Fuso horário"
                valor: Sistema.fusoLegivel
                habilitado: !Sistema.ocupado
                onConfirmado: secao.escolherFuso()
            }
            TituloGrupo { visible: !Sistema.horaAutomatica; texto: "Data e hora" }
            LinhaAjuste {
                visible: !Sistema.horaAutomatica
                rotulo: "Dia"; valor: pagina.dois(pagina.dia)
                onAjustar: (d) => pagina.dia = pagina.girar(pagina.dia, d, 1, pagina.diasNoMes())
            }
            LinhaAjuste {
                visible: !Sistema.horaAutomatica
                rotulo: "Mês"; valor: pagina.dois(pagina.mes)
                onAjustar: (d) => { pagina.mes = pagina.girar(pagina.mes, d, 1, 12); pagina.dia = Math.min(pagina.dia, pagina.diasNoMes()) }
            }
            LinhaAjuste {
                visible: !Sistema.horaAutomatica
                rotulo: "Ano"; valor: pagina.ano
                onAjustar: (d) => pagina.ano = Math.max(2024, Math.min(2099, pagina.ano + d))
            }
            LinhaAjuste {
                visible: !Sistema.horaAutomatica
                rotulo: "Hora"; valor: pagina.dois(pagina.hora)
                onAjustar: (d) => pagina.hora = pagina.girar(pagina.hora, d, 0, 23)
            }
            LinhaAjuste {
                visible: !Sistema.horaAutomatica
                rotulo: "Minuto"; valor: pagina.dois(pagina.minuto)
                onAjustar: (d) => pagina.minuto = pagina.girar(pagina.minuto, d, 0, 59)
            }
            Item { visible: !Sistema.horaAutomatica; width: 1; height: 16 }
            BotaoDialogo {
                visible: !Sistema.horaAutomatica
                width: 280
                principal: true
                texto: Sistema.ocupado ? "Salvando..." : "Aplicar data e hora"
                habilitado: !Sistema.ocupado
                onConfirmado: Sistema.definirDataHora(pagina.ano, pagina.mes, pagina.dia, pagina.hora, pagina.minuto)
            }
        }
    }
}
