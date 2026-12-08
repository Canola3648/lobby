import QtQuick
import Lobby.Shell

Column {
    id: secao
    property var tela
    LinhaPreferencia {
        objectName: "linha_repousoAutomatico"
        tela: secao.tela
        rotulo: "Automático"
        chave: "repouso/automatico"
        opcoes: ["1 minuto", "3 minutos", "5 minutos", "10 minutos", "30 minutos", "1 hora", "Nunca"]
        valores: [1, 3, 5, 10, 30, 60, 0]
        notaPainel: "Tempo sem uso até o modo repouso ser ativado."
    }
    LinhaSimNao {
        rotulo: "Suspender ao reproduzir conteúdo"
        chave: "repouso/duranteConteudo"
        nota: "Evita que o modo repouso automático seja ativado durante vídeos. O aparelho entrará em repouso depois de quatro horas."
    }
    LinhaSimNao {
        visible: EstadoSistema.bateriaPresente
        rotulo: "Sair se o carregador for desconectado"
        chave: "repouso/carregador"
    }
}
