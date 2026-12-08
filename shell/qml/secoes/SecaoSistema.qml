import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    LinhaInformacao { objectName: "info_versao"; rotulo: "Versão do Aspis"; valor: Configuracoes.versao }
    LinhaInformacao { rotulo: "Idioma"; valor: EstadoSistema.idioma }
    LinhaInformacao { rotulo: "Fuso horário"; valor: EstadoSistema.fusoHorario }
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
    Component.onCompleted: Audio.atualizar()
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
        onConfirmado: secao.tela.confirmar("As configurações do Aspis voltarão ao padrão.\nSeu perfil não será alterado.",
                                           "Restaurar", () => Configuracoes.restaurarPadroes())
    }
}
