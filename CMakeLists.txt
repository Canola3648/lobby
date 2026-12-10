cmake_minimum_required(VERSION 3.25)
project(lblaunch VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Quick DBus Network)
qt_standard_project_setup(REQUIRES 6.8)

# Todos os módulos QML gerados ficam juntos em build/qml.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)

option(LBLAUNCH_BUILD_TESTS "Compila os testes" ON)
option(LBLAUNCH_BUILD_SPIKES "Compila os testes de viabilidade (spikes/)" OFF)

add_subdirectory(shell)
add_subdirectory(browser)

# TermChat (Serviço online): núcleo em C com projeto CMake próprio, compilado
# à parte em build/termchat. Só com o libsodium-dev instalado; sem ele o Lobby
# compila igual e o Serviço online aparece como indisponível.
find_path(LBLAUNCH_SODIUM_H sodium.h)
if(LBLAUNCH_SODIUM_H)
    include(ExternalProject)
    ExternalProject_Add(termchat
        SOURCE_DIR ${CMAKE_SOURCE_DIR}/third_party/termchat
        BINARY_DIR ${CMAKE_BINARY_DIR}/termchat
        CMAKE_ARGS -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=<INSTALL_DIR>
        INSTALL_COMMAND ""
        BUILD_ALWAYS ON)
    set(LBLAUNCH_TERMCHATD ${CMAKE_BINARY_DIR}/termchat/termchatd)
else()
    message(STATUS "libsodium-dev não encontrado: o TermChat (Serviço online) não será compilado")
endif()

if(LBLAUNCH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    if(LBLAUNCH_SODIUM_H)
        # Testes do próprio TermChat (sem rede; o tor_smoke roda à mão).
        add_test(NAME termchat COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR}/termchat --output-on-failure)
    endif()
endif()

if(LBLAUNCH_BUILD_SPIKES)
    add_subdirectory(spikes/compositor)
endif()

# Sessão e dados (instalados pelos pacotes lblaunch-session e lblaunch-data).
include(GNUInstallDirs)
install(PROGRAMS session/lblaunch-session DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES session/lblaunch.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/wayland-sessions)
# Login automático no tty1 (opcional, ligado com "lblaunch-autologin ativar USUARIO").
install(PROGRAMS session/lblaunch-autologin DESTINATION ${CMAKE_INSTALL_SBINDIR})
install(FILES session/lblaunch-profile.sh DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/profile.d RENAME lblaunch.sh)
install(DIRECTORY assets/ DESTINATION ${CMAKE_INSTALL_DATADIR}/lblaunch)
