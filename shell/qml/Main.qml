// Janela principal do shell. Por enquanto vazia: só o fundo do tema.
import QtQuick
import QtQuick.Window

Window {
    id: janela
    objectName: "janelaPrincipal"
    width: Theme.larguraReferencia
    height: Theme.alturaReferencia
    visible: true
    title: "Aspis"
    color: Theme.fundo
}
