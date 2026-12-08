import QtQuick
import Aspis.Shell

Column {
    id: secao
    property var tela
    LinhaConfiguracao {
        rotulo: "Configurar o controle parental"
        nota: "Restrinja quais jogos e apps podem ser abertos neste aparelho."
        onConfirmado: secao.tela.avisar("O controle parental vai funcionar junto com a biblioteca de jogos, que ainda está sendo feita.")
    }
}
