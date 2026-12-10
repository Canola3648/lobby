// Serviço do teclado virtual: um campo pede para ser editado e o Main
// mostra o TecladoVirtual por cima de tudo enquanto "campo" não for nulo.
pragma Singleton
import QtQuick

QtObject {
    // CampoTexto em edição (ou null).
    property var field: null
    readonly property bool isOpen: field !== null

    function open(c) { field = c }
    function close() { field = null }
}
