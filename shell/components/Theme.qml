// Cores e medidas do tema (ver docs/especificacao-ui.md). Escuro por padrão;
// o claro é escolhido em Configurações > Temas.
pragma Singleton
import QtQuick
import Aspis.Shell

QtObject {
    readonly property bool claro: Configuracoes.temaClaro

    readonly property color fundo: claro ? "#EBEBEE" : "#2B2B2F"
    readonly property color painel: claro ? "#FFFFFF" : "#232327"
    readonly property color painelClaro: claro ? "#DCDCE0" : "#3A3A40"
    // Menu lateral das telas divididas (Configurações, Página do usuário).
    readonly property color menuLateral: claro ? "#E0E0E4" : "#28282C"
    readonly property color texto: claro ? "#2B2B2F" : "#EDEDF0"
    readonly property color textoSuave: claro ? "#4A4A52" : "#C9C9D0"
    readonly property color textoSecundario: claro ? "#6A6A72" : "#A5A5AD"
    readonly property color textoDesativado: claro ? "#9A9AA2" : "#77777F"
    readonly property color linha: claro ? "#C4C4CA" : "#47474E"
    readonly property color linhaFraca: claro ? "#D4D4D9" : "#3F3F45"
    readonly property color divisoria: claro ? "#B4B4BA" : "#4A4A52"
    readonly property color selecionado: claro ? "#FFFFFF" : "#232327"
    readonly property color destaque: claro ? "#11946A" : "#58D8A4"
    readonly property color administrador: "#F2C14E"
    readonly property color erro: claro ? "#C0392B" : "#FF9B8A"
    // Véu atrás de diálogos e painéis.
    readonly property color veu: Qt.rgba(20 / 255, 20 / 255, 24 / 255, claro ? 0.45 : 0.6)
    readonly property color cartao: claro ? "#F7F7F9" : "#3A3A40"

    // Resolução de referência do mockup.
    readonly property int larguraReferencia: 1280
    readonly property int alturaReferencia: 720
}
