# lblaunch-browser: navegador em processo próprio (QtWebEngine). Só é compilado
# quando o QtWebEngine está instalado (pacote qt6-webengine-dev).
find_package(Qt6 6.8 QUIET COMPONENTS WebEngineQuick Network)
if(NOT Qt6WebEngineQuick_FOUND)
    message(STATUS "QtWebEngine não encontrado: lblaunch-browser não será compilado")
    return()
endif()
find_package(SDL2 REQUIRED CONFIG)

qt_add_executable(lblaunch-browser main.cpp controle.h controle.cpp
    bloqueador.h bloqueador.cpp favoritos.h favoritos.cpp)
qt_add_qml_module(lblaunch-browser
    URI Lobby.Navegador
    VERSION 1.0
    QML_FILES Navegador.qml
    RESOURCES inicio.html
)
target_link_libraries(lblaunch-browser PRIVATE Qt6::Quick Qt6::DBus Qt6::WebEngineQuick Qt6::Network SDL2::SDL2)
install(TARGETS lblaunch-browser RUNTIME DESTINATION bin)
