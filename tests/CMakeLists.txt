find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)

qt_add_executable(tst_aspis_shell tst_aspis_shell.cpp)
target_link_libraries(tst_aspis_shell PRIVATE Qt6::Quick Qt6::QuickTest aspis_shell_uiplugin)
target_compile_definitions(tst_aspis_shell PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")

add_test(NAME tst_aspis_shell COMMAND tst_aspis_shell)
# Sem tela: roda com a plataforma offscreen e o renderizador por software.
set_tests_properties(tst_aspis_shell PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;ASPIS_SEM_POLKIT=1;ASPIS_NOVIDADES_SEM_REDE=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-teste;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/dados-teste;XDG_DATA_DIRS=${CMAKE_CURRENT_SOURCE_DIR}/dados;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/estado-teste;ASPIS_PASTA_CAPTURAS=${CMAKE_CURRENT_BINARY_DIR}/config-teste/capturas")
# Configuração limpa a cada execução (primeiro boot, perfil).
add_test(NAME limpar_config COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_CURRENT_BINARY_DIR}/config-teste)
set_tests_properties(limpar_config PROPERTIES FIXTURES_SETUP config)
set_tests_properties(tst_aspis_shell PROPERTIES FIXTURES_REQUIRED config)

# Regras de entrada em C++ (sem QML).
find_package(Qt6 6.8 REQUIRED COMPONENTS Test Network)
qt_add_executable(tst_entrada tst_entrada.cpp)
target_link_libraries(tst_entrada PRIVATE Qt6::Test aspis_shell_ui)
add_test(NAME tst_entrada COMMAND tst_entrada)
set_tests_properties(tst_entrada PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_estadosistema tst_estadosistema.cpp)
target_link_libraries(tst_estadosistema PRIVATE Qt6::Test aspis_shell_ui)
add_test(NAME tst_estadosistema COMMAND tst_estadosistema)

qt_add_executable(tst_contas tst_contas.cpp)
target_link_libraries(tst_contas PRIVATE Qt6::Test aspis_shell_ui)
add_test(NAME tst_contas COMMAND tst_contas)

qt_add_executable(tst_internet tst_internet.cpp)
target_link_libraries(tst_internet PRIVATE Qt6::Test aspis_shell_ui)
add_test(NAME tst_internet COMMAND tst_internet)

qt_add_executable(tst_servicos tst_servicos.cpp)
target_link_libraries(tst_servicos PRIVATE Qt6::Test aspis_shell_ui)
add_test(NAME tst_servicos COMMAND tst_servicos)

qt_add_executable(tst_jogos tst_jogos.cpp)
target_link_libraries(tst_jogos PRIVATE Qt6::Test Qt6::Network aspis_shell_ui)
add_test(NAME tst_jogos COMMAND tst_jogos)
set_tests_properties(tst_jogos PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/estado-teste")

qt_add_executable(tst_novidades tst_novidades.cpp)
target_link_libraries(tst_novidades PRIVATE Qt6::Test aspis_shell_ui)
add_test(NAME tst_novidades COMMAND tst_novidades)
