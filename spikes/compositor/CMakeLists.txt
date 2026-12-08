# Teste de viabilidade: o próprio shell como compositor Wayland (QtWaylandCompositor),
# rodando direto no KMS/DRM com eglfs, mostrando um "jogo" (cliente Wayland)
# e uma camada "Home" por cima dele.
find_package(Qt6 6.8 REQUIRED COMPONENTS WaylandCompositor)

qt_add_executable(aspis-spike-compositor main.cpp)
qt_add_qml_module(aspis-spike-compositor
    URI Aspis.SpikeCompositor
    VERSION 1.0
    QML_FILES Compositor.qml
)
target_link_libraries(aspis-spike-compositor PRIVATE Qt6::Quick Qt6::WaylandCompositor)
