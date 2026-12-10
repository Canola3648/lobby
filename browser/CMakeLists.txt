# lblaunch-browser: navegador em processo próprio (QtWebEngine). Só é compilado
# quando o QtWebEngine está instalado (pacote qt6-webengine-dev).
find_package(Qt6 6.8 QUIET COMPONENTS WebEngineQuick Network)
if(NOT Qt6WebEngineQuick_FOUND)
    message(STATUS "QtWebEngine não encontrado: lblaunch-browser não será compilado")
    return()
endif()
find_package(SDL2 REQUIRED CONFIG)

qt_add_executable(lblaunch-browser main.cpp controller.h controller.cpp
    blocker.h blocker.cpp favorites.h favorites.cpp)
qt_add_qml_module(lblaunch-browser
    URI Lobby.Browser
    VERSION 1.0
    QML_FILES Browser.qml
    RESOURCES start.html
)
target_include_directories(lblaunch-browser PRIVATE ${PROJECT_SOURCE_DIR}/shell)
# Interface translations (the same JSON files as the shell).
qt_add_resources(lblaunch-browser "lblaunch_browser_i18n"
    PREFIX "/lblaunch"
    BASE "${PROJECT_SOURCE_DIR}/assets"
    FILES "${PROJECT_SOURCE_DIR}/assets/i18n/pt_BR.json")
target_link_libraries(lblaunch-browser PRIVATE Qt6::Quick Qt6::DBus Qt6::WebEngineQuick Qt6::Network SDL2::SDL2)
install(TARGETS lblaunch-browser RUNTIME DESTINATION bin)
