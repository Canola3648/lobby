// Backend de controles via SDL2: detecta a família do controle e repassa
// os botões, pela posição física, para a Entrada.
#pragma once

#include <QHash>
#include <QObject>
#include <QTimer>

class Input;
struct _SDL_GameController;

class SdlControllers : public QObject
{
    Q_OBJECT
public:
    explicit SdlControllers(Input *input, QObject *parent = nullptr);
    ~SdlControllers() override;

    bool isStarted() const { return m_isStarted; }

private:
    void read();
    void open(int idx);
    void close(int instance);
    void axis(int instance, int axis, int value);

    struct Controller {
        _SDL_GameController *pointer = nullptr;
        int axisX = 0; // -1, 0, 1 (analógico esquerdo virando direcional)
        int axisY = 0;
    };

    Input *m_input;
    QTimer m_reading;
    QHash<int, Controller> m_controllers;
    bool m_isStarted = false;
};
