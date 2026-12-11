cmake_minimum_required(VERSION 3.25)
project(lblaunch VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Quick DBus Network)
qt_standard_project_setup(REQUIRES 6.8)

# All generated QML modules go together in build/qml.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)

option(LBLAUNCH_BUILD_TESTS "Compila os testes" ON)
option(LBLAUNCH_BUILD_SPIKES "Compila os testes de viabilidade (spikes/)" OFF)

add_subdirectory(shell)
add_subdirectory(browser)

# TermChat (online service): C core with its own CMake project, built separately
# in build/termchat. Only with libsodium-dev installed; without it Lobby builds
# the same and the online service shows as unavailable. third_party/termchat is
# a git submodule (git submodule update --init).
find_path(LBLAUNCH_SODIUM_H sodium.h)
if(LBLAUNCH_SODIUM_H AND NOT EXISTS ${CMAKE_SOURCE_DIR}/third_party/termchat/CMakeLists.txt)
    message(WARNING "third_party/termchat is empty: run 'git submodule update --init' to build the online service")
    unset(LBLAUNCH_SODIUM_H CACHE)
    set(LBLAUNCH_SODIUM_H "")
endif()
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
    message(STATUS "libsodium-dev not found: TermChat (online service) will not be built")
endif()

if(LBLAUNCH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    if(LBLAUNCH_SODIUM_H)
        # TermChat's own tests (no network; tor_smoke is run by hand).
        add_test(NAME termchat COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR}/termchat --output-on-failure)
    endif()
endif()

if(LBLAUNCH_BUILD_SPIKES)
    add_subdirectory(spikes/compositor)
endif()

# Session and data (installed by the lblaunch-session and lblaunch-data
# packages).
include(GNUInstallDirs)
install(PROGRAMS session/lblaunch-session DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES session/lblaunch.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/wayland-sessions)
# Automatic login on tty1 (optional, turned on with "lblaunch-autologin enable USER").
install(PROGRAMS session/lblaunch-autologin DESTINATION ${CMAKE_INSTALL_SBINDIR})
install(FILES session/lblaunch-profile.sh DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/profile.d RENAME lblaunch.sh)
install(DIRECTORY assets/ DESTINATION ${CMAKE_INSTALL_DATADIR}/lblaunch)
