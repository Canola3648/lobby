# Teste de viabilidade: o próprio shell como compositor Wayland (QtWaylandCompositor),
# rodando direto no KMS/DRM com eglfs, mostrando um "jogo" (cliente Wayland)
# e uma camada "Home" por cima dele.
find_package(Qt6 6.8 REQUIRED COMPONENTS WaylandCompositor)

qt_add_executable(lblaunch-spike-compositor main.cpp)
qt_add_qml_module(lblaunch-spike-compositor
    URI Lobby.SpikeCompositor
    VERSION 1.0
    QML_FILES Compositor.qml
)
target_link_libraries(lblaunch-spike-compositor PRIVATE Qt6::Quick Qt6::WaylandCompositor)
