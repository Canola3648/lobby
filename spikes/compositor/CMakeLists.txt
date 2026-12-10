# Feasibility test: the shell itself as a Wayland compositor (QtWaylandCompositor),
# running straight on KMS/DRM with eglfs, showing a "game" (Wayland client) and a
# "Home" layer on top of it.
find_package(Qt6 6.8 REQUIRED COMPONENTS WaylandCompositor)

qt_add_executable(lblaunch-spike-compositor main.cpp)
qt_add_qml_module(lblaunch-spike-compositor
    URI Lobby.SpikeCompositor
    VERSION 1.0
    QML_FILES Compositor.qml
)
target_link_libraries(lblaunch-spike-compositor PRIVATE Qt6::Quick Qt6::WaylandCompositor)
