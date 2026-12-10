find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)

qt_add_executable(tst_lblaunch tst_lblaunch.cpp)
target_link_libraries(tst_lblaunch PRIVATE Qt6::Quick Qt6::QuickTest lblaunch_uiplugin)
target_compile_definitions(tst_lblaunch PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")

add_test(NAME tst_lblaunch COMMAND tst_lblaunch)
# No screen: runs with the offscreen platform and the software renderer.
set_tests_properties(tst_lblaunch PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LBLAUNCH_LANG=en;QT_QUICK_BACKEND=software;LBLAUNCH_NO_POLKIT=1;LBLAUNCH_NO_POWER=1;LBLAUNCH_FAKE_CONNECTION_TEST=1;LBLAUNCH_NO_SOCIAL=1;LBLAUNCH_NEWS_OFFLINE=1;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-test;XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/data-test;XDG_DATA_DIRS=${CMAKE_CURRENT_SOURCE_DIR}/data;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/state-test;LBLAUNCH_SCREENSHOTS_DIR=${CMAKE_CURRENT_BINARY_DIR}/config-test/screenshots")
# Clean settings on every run (first boot, profile).
add_test(NAME clear_config COMMAND ${CMAKE_COMMAND} -E rm -rf ${CMAKE_CURRENT_BINARY_DIR}/config-test)
set_tests_properties(clear_config PROPERTIES FIXTURES_SETUP config)
set_tests_properties(tst_lblaunch PROPERTIES FIXTURES_REQUIRED config)

# Input rules in C++ (without QML).
find_package(Qt6 6.8 REQUIRED COMPONENTS Test Network)
qt_add_executable(tst_input tst_input.cpp)
target_link_libraries(tst_input PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_input COMMAND tst_input)
set_tests_properties(tst_input PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(tst_systemstate tst_systemstate.cpp)
target_link_libraries(tst_systemstate PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_systemstate COMMAND tst_systemstate)

qt_add_executable(tst_accounts tst_accounts.cpp)
target_link_libraries(tst_accounts PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_accounts COMMAND tst_accounts)

qt_add_executable(tst_internet tst_internet.cpp)
target_link_libraries(tst_internet PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_internet COMMAND tst_internet)
set_tests_properties(tst_internet PROPERTIES ENVIRONMENT "LBLAUNCH_LANG=en")

qt_add_executable(tst_services tst_services.cpp)
target_link_libraries(tst_services PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_services COMMAND tst_services)

# Performance profiles against a fake power-profiles-daemon on the session
# D-Bus.
qt_add_executable(tst_performance tst_performance.cpp)
target_link_libraries(tst_performance PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_performance COMMAND dbus-run-session -- $<TARGET_FILE:tst_performance>)

qt_add_executable(tst_games tst_games.cpp)
target_link_libraries(tst_games PRIVATE Qt6::Test Qt6::Network lblaunch_ui)
add_test(NAME tst_games COMMAND tst_games)
set_tests_properties(tst_games PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_STATE_HOME=${CMAKE_CURRENT_BINARY_DIR}/state-test")

qt_add_executable(tst_news tst_news.cpp)
target_link_libraries(tst_news PRIVATE Qt6::Test lblaunch_ui)
add_test(NAME tst_news COMMAND tst_news)

# Online service against the real termchatd (direct mode, without Tor).
if(LBLAUNCH_TERMCHATD)
    qt_add_executable(tst_social tst_social.cpp)
    target_link_libraries(tst_social PRIVATE Qt6::Test Qt6::Network lblaunch_ui)
    target_compile_definitions(tst_social PRIVATE LBLAUNCH_TERMCHATD="${LBLAUNCH_TERMCHATD}")
    add_dependencies(tst_social termchat)
    add_test(NAME tst_social COMMAND tst_social)
    set_tests_properties(tst_social PROPERTIES ENVIRONMENT "XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/config-social")
endif()
