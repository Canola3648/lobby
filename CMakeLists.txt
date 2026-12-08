cmake_minimum_required(VERSION 3.25)
project(aspis VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Quick DBus)
qt_standard_project_setup(REQUIRES 6.8)

# Todos os módulos QML gerados ficam juntos em build/qml.
set(QT_QML_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml)

option(ASPIS_BUILD_TESTS "Compila os testes" ON)
option(ASPIS_BUILD_SPIKES "Compila os testes de viabilidade (spikes/)" OFF)

add_subdirectory(shell)

if(ASPIS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(ASPIS_BUILD_SPIKES)
    add_subdirectory(spikes/compositor)
endif()
