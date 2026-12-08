// Serviço do teclado virtual: um campo pede para ser editado e o Main
// mostra o TecladoVirtual por cima de tudo enquanto "campo" não for nulo.
pragma Singleton
import QtQuick

QtObject {
    // CampoTexto em edição (ou null).
    property var campo: null
    readonly property bool aberto: campo !== null

    function abrir(c) { campo = c }
    function fechar() { campo = null }
}
