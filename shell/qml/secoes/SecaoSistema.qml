import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    LinhaInformacao { objectName: "info_versao"; rotulo: "Versão do Aspis"; valor: Configuracoes.versao }
    LinhaInformacao { rotulo: "Idioma"; valor: EstadoSistema.idioma }
    LinhaInformacao { rotulo: "Fuso horário"; valor: EstadoSistema.fusoHorario }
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
