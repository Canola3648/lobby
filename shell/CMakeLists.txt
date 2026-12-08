# Interface QML do shell como biblioteca estática + plugin, para o
# executável e os testes usarem o mesmo módulo Aspis.Shell.
qt_add_library(aspis_shell_ui STATIC)
# Precisa vir antes do qt_add_qml_module.
set_source_files_properties(components/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(aspis_shell_ui
    URI Aspis.Shell
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        components/Theme.qml
)
target_link_libraries(aspis_shell_ui PRIVATE Qt6::Quick)

qt_add_executable(aspis-shell main.cpp)
target_link_libraries(aspis-shell PRIVATE Qt6::Core Qt6::Gui Qt6::Quick aspis_shell_uiplugin)

install(TARGETS aspis-shell RUNTIME DESTINATION bin)
