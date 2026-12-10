// Cores e medidas do tema (ver docs/especificacao-ui.md). Escuro por padrão;
// o claro é escolhido em Configurações > Temas.
pragma Singleton
import QtQuick
import Lobby.Shell

QtObject {
    readonly property bool isLight: Settings.lightTheme

    readonly property color background: isLight ? "#EBEBEE" : "#2B2B2F"
    readonly property color panel: isLight ? "#FFFFFF" : "#232327"
    readonly property color lightPanel: isLight ? "#DCDCE0" : "#3A3A40"
    // Menu lateral das telas divididas (Configurações, Página do usuário).
    readonly property color sideMenu: isLight ? "#E0E0E4" : "#28282C"
    readonly property color text: isLight ? "#2B2B2F" : "#EDEDF0"
    readonly property color softText: isLight ? "#4A4A52" : "#C9C9D0"
    readonly property color secondaryText: isLight ? "#6A6A72" : "#A5A5AD"
    readonly property color disabledText: isLight ? "#9A9AA2" : "#77777F"
    readonly property color line: isLight ? "#C4C4CA" : "#47474E"
    readonly property color weakLine: isLight ? "#D4D4D9" : "#3F3F45"
    readonly property color divider: isLight ? "#B4B4BA" : "#4A4A52"
    readonly property color selected: isLight ? "#FFFFFF" : "#232327"
    readonly property color accent: isLight ? "#11946A" : "#58D8A4"
    readonly property color admin: "#F2C14E"
    readonly property color error: isLight ? "#C0392B" : "#FF9B8A"
    // Véu atrás de diálogos e painéis.
    readonly property color veil: Qt.rgba(20 / 255, 20 / 255, 24 / 255, isLight ? 0.45 : 0.6)
    readonly property color card: isLight ? "#F7F7F9" : "#3A3A40"

    // Resolução de referência do mockup.
    readonly property int referenceWidth: 1280
    readonly property int referenceHeight: 720
}
