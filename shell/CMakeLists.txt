# Interface QML do shell como biblioteca estática + plugin, para o
# executável e os testes usarem o mesmo módulo Aspis.Shell.
qt_add_library(aspis_shell_ui STATIC)
# Precisa vir antes do qt_add_qml_module.
set_source_files_properties(components/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(aspis_shell_ui
    URI Aspis.Shell
    VERSION 1.0
    SOURCES
        input/entrada.h input/entrada.cpp
        input/motorfoco.h input/motorfoco.cpp
        input/areafocavel.h input/areafocavel.cpp
    QML_FILES
        qml/Main.qml
        qml/TelaTeste.qml
        components/Theme.qml
        components/Rodape.qml
        components/Selecionavel.qml
)
target_include_directories(aspis_shell_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/input)
target_link_libraries(aspis_shell_ui PUBLIC Qt6::Quick)

# Ícones e desenhos próprios do Aspis (assets/), em qrc:/aspis/...
qt_add_resources(aspis_shell_ui "aspis_assets"
    PREFIX "/aspis"
    BASE "${PROJECT_SOURCE_DIR}/assets"
    FILES
        ${PROJECT_SOURCE_DIR}/assets/dispositivos/teclado.svg
        ${PROJECT_SOURCE_DIR}/assets/dispositivos/xbox.svg
        ${PROJECT_SOURCE_DIR}/assets/dispositivos/playstation.svg
        ${PROJECT_SOURCE_DIR}/assets/dispositivos/nintendo.svg
        ${PROJECT_SOURCE_DIR}/assets/dispositivos/portatil.svg
)

find_package(SDL2 REQUIRED CONFIG)

qt_add_executable(aspis-shell main.cpp input/controlessdl.h input/controlessdl.cpp)
target_link_libraries(aspis-shell PRIVATE Qt6::Core Qt6::Gui Qt6::Quick aspis_shell_ui aspis_shell_uiplugin SDL2::SDL2)

install(TARGETS aspis-shell RUNTIME DESTINATION bin)
