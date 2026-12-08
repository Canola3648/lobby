// Cores e medidas do tema escuro (ver docs/especificacao-ui.md).
pragma Singleton
import QtQuick

QtObject {
    readonly property color fundo: "#2B2B2F"
    readonly property color painel: "#232327"
    readonly property color painelClaro: "#3A3A40"
    readonly property color texto: "#EDEDF0"
    readonly property color textoSecundario: "#A5A5AD"
    readonly property color linha: "#47474E"
    readonly property color destaque: "#58D8A4"
    readonly property color administrador: "#F2C14E"

    // Resolução de referência do mockup.
    readonly property int larguraReferencia: 1280
    readonly property int alturaReferencia: 720
}
