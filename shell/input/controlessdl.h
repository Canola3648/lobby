// Backend de controles via SDL2: detecta a família do controle e repassa
// os botões, pela posição física, para a Entrada.
#pragma once

#include <QHash>
#include <QObject>
#include <QTimer>

class Entrada;
struct _SDL_GameController;

class ControlesSdl : public QObject
{
    Q_OBJECT
public:
    explicit ControlesSdl(Entrada *entrada, QObject *parent = nullptr);
    ~ControlesSdl() override;

    bool iniciado() const { return m_iniciado; }

private:
    void ler();
    void abrir(int indice);
    void fechar(int instancia);
    void eixo(int instancia, int eixo, int valor);

    struct Controle {
        _SDL_GameController *ponteiro = nullptr;
        int eixoX = 0; // -1, 0, 1 (analógico esquerdo virando direcional)
        int eixoY = 0;
    };

    Entrada *m_entrada;
    QTimer m_leitura;
    QHash<int, Controle> m_controles;
    bool m_iniciado = false;
};
