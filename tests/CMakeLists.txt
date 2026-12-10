find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)

qt_add_executable(tst_lblaunch tst_lblaunch.cpp)
target_link_libraries(tst_lblaunch PRIVATE Qt6::Quick Qt6::QuickTest lblaunch_uiplugin)
target_compile_definitions(tst_lblaunch PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")

add_test(NAME tst_lblaunch COMMAND tst_lblaunch)
# Sem tela: roda com a plataforma offscreen e o renderizador por software.
set_tests_properties(tst_lblaunch PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;LBLAUNCH_SEM_POLKIT=1;LBLAUNCH_SEM_ENERGIA=1;LBLAUNCH_TESTE_CONEXAO_FALSO=1;LBLAUNCH_SEM_SOCIAL=1;LBLAUNCH_NOVIDADES_SEM_REDE=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-teste;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/dados-teste;XDG_DATA_DIRS=${CMAKE_CURRENT_SOURCE_DIR}/dados;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/estado-teste;LBLAUNCH_PASTA_CAPTURAS=${CMAKE_CURRENT_BINARY_DIR}/config-teste/capturas")
# Configuração limpa a cada execução (primeiro boot, perfil).
add_test(NAME limpar_config COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_CURRENT_BINARY_DIR}/config-teste)
set_tests_properties(limpar_config PROPERTIES FIXTURES_SETUP config)
set_tests_properties(tst_lblaunch PROPERTIES FIXTURES_REQUIRED config)

# Regras de entrada em C++ (sem QML).
find_package(Qt6 6.8 REQUIRED COMPONENTS Test Network)
qt_add_executable(tst_entrada tst_entrada.cpp)
target_link_libraries(tst_entrada PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_entrada COMMAND tst_entrada)
set_tests_properties(tst_entrada PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_estadosistema tst_estadosistema.cpp)
target_link_libraries(tst_estadosistema PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_estadosistema COMMAND tst_estadosistema)

qt_add_executable(tst_contas tst_contas.cpp)
target_link_libraries(tst_contas PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_contas COMMAND tst_contas)

qt_add_executable(tst_internet tst_internet.cpp)
target_link_libraries(tst_internet PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_internet COMMAND tst_internet)

qt_add_executable(tst_servicos tst_servicos.cpp)
target_link_libraries(tst_servicos PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_servicos COMMAND tst_servicos)

# Perfis de desempenho contra um power-profiles-daemon falso no D-Bus da sessão.
qt_add_executable(tst_desempenho tst_desempenho.cpp)
target_link_libraries(tst_desempenho PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_desempenho COMMAND dbus-run-session -- $<TARGET_FILE:tst_desempenho>)

qt_add_executable(tst_jogos tst_jogos.cpp)
target_link_libraries(tst_jogos PRIVATE Qt6::Test Qt6::Network lblaunch_ui)
add_test(NAME tst_jogos COMMAND tst_jogos)
set_tests_properties(tst_jogos PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/estado-teste")

qt_add_executable(tst_novidades tst_novidades.cpp)
target_link_libraries(tst_novidades PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_novidades COMMAND tst_novidades)

# Serviço online contra o termchatd de verdade (modo direto, sem Tor).
if(LBLAUNCH_TERMCHATD)
    qt_add_executable(tst_social tst_social.cpp)
    target_link_libraries(tst_social PRIVATE Qt6::Test Qt6::Network lblaunch_ui)
    target_compile_definitions(tst_social PRIVATE LBLAUNCH_TERMCHATD="${LBLAUNCH_TERMCHATD}")
    add_dependencies(tst_social termchat)
    add_test(NAME tst_social COMMAND tst_social)
    set_tests_properties(tst_social PROPERTIES ENVIRONMENT "XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-social")
endif()
