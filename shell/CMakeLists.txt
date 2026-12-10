# Interface QML do shell como biblioteca estática + plugin, para o
# executável e os testes usarem o mesmo módulo Lobby.Shell.
qt_add_library(lblaunch_ui STATIC)
# Precisa vir antes do qt_add_qml_module.
set_source_files_properties(components/Theme.qml components/Keyboard.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(lblaunch_ui
    URI Lobby.Shell
    VERSION 1.0
    SOURCES
        input/input.h input/input.cpp
        input/focusengine.h input/focusengine.cpp
        input/focusablearea.h input/focusablearea.cpp
        backends/systemstate.h backends/systemstate.cpp
        backends/user.h backends/user.cpp
        backends/displaypower.h backends/displaypower.cpp
        backends/accounts.h backends/accounts.cpp
        backends/settings.h backends/settings.cpp
        backends/storage.h backends/storage.cpp
        backends/internet.h backends/internet.cpp
        backends/connectiontest.h backends/connectiontest.cpp
        backends/audio.h backends/audio.cpp
        backends/brightness.h backends/brightness.cpp
        backends/performance.h backends/performance.cpp
        backends/viewporter.h
        backends/networks.h backends/networks.cpp
        backends/bluetooth.h backends/bluetooth.cpp
        backends/polkitagent.h backends/polkitagent.cpp
        backends/system.h backends/system.cpp
        backends/users.h backends/users.cpp
        backends/captures.h backends/captures.cpp
        backends/recording.h backends/recording.cpp
        backends/social.h backends/social.cpp
        backends/gallery.h backends/gallery.cpp
        backends/news.h backends/news.cpp
        backends/remotekeyboard.h backends/remotekeyboard.cpp
        ../launcher/library.h ../launcher/library.cpp
        ../launcher/execution.h ../launcher/execution.cpp
    QML_FILES
        qml/Main.qml
        qml/TestScreen.qml
        qml/LockScreen.qml
        qml/HomeScreen.qml
        qml/PlaceholderScreen.qml
        qml/PowerDialog.qml
        qml/SleepScreen.qml
        qml/FirstBootScreen.qml
        qml/SettingsScreen.qml
        qml/Subscreen.qml
        qml/GamesCompositor.qml
        qml/QuickMenu.qml
        qml/ChooseUser.qml
        qml/GameOptions.qml
        qml/GalleryScreen.qml
        qml/PlayerVideo.qml
        qml/sections/SectionSupport.qml
        qml/sections/SectionAvatar.qml
        qml/sections/SectionAirplane.qml
        qml/sections/SectionLock.qml
        qml/sections/SectionBluetooth.qml
        qml/sections/SectionBrightness.qml
        qml/sections/SectionControllers.qml
        qml/sections/SectionSavedData.qml
        qml/sections/SectionInternet.qml
        qml/sections/SectionNfc.qml
        qml/sections/SectionNotifications.qml
        qml/sections/SectionParental.qml
        qml/sections/SectionSleep.qml
        qml/sections/SectionSystem.qml
        qml/sections/SectionThemes.qml
        qml/sections/SectionUsers.qml
        qml/UserScreen.qml
        qml/ControllersScreen.qml
        qml/NewsScreen.qml
        qml/CartridgesScreen.qml
        qml/profile/EditNickname.qml
        qml/profile/ProfileProfile.qml
        qml/profile/ProfileFriends.qml
        qml/profile/ProfileConversations.qml
        qml/profile/Conversation.qml
        qml/profile/ProfilePopular.qml
        qml/profile/ProfileInvites.qml
        qml/profile/ProfileSuggestions.qml
        qml/profile/ProfileAddFriend.qml
        qml/profile/ProfileSettings.qml
        components/Theme.qml
        components/Footer.qml
        components/Selectable.qml
        components/Glyph.qml
        components/StatusBar.qml
        components/Avatar.qml
        components/Keyboard.qml
        components/InputField.qml
        components/VirtualKeyboard.qml
        components/DialogButton.qml
        components/Icon.qml
        components/PasswordCard.qml
        components/SettingRow.qml
        components/SliderRow.qml
        components/AdjustmentRow.qml
        components/InfoRow.qml
        components/TableRow.qml
        components/YesNoRow.qml
        components/PreferenceRow.qml
        components/GroupTitle.qml
        components/Message.qml
        components/FriendAvatar.qml
        components/FriendRow.qml
        components/OfflineNotice.qml
        components/ChoicePanel.qml
        components/ConfirmationDialog.qml
)
target_compile_definitions(lblaunch_ui PRIVATE LBLAUNCH_VERSION="${PROJECT_VERSION}")
target_include_directories(lblaunch_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/input ${CMAKE_CURRENT_SOURCE_DIR}/backends ${CMAKE_CURRENT_SOURCE_DIR}/../launcher)
find_package(PkgConfig REQUIRED)
find_package(PolkitQt6-1 REQUIRED)
find_package(Qt6 6.8 REQUIRED COMPONENTS WaylandCompositor)
pkg_check_modules(LIBDRM REQUIRED IMPORTED_TARGET libdrm)
target_link_libraries(lblaunch_ui PUBLIC Qt6::Quick Qt6::DBus Qt6::WaylandCompositor Qt6::Network PkgConfig::LIBDRM PolkitQt6-1::Agent util crypt)

# Ícones e desenhos próprios do Lobby (assets/), em qrc:/lblaunch/...
file(GLOB lblaunch_svgs CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/assets/*/*.svg" "${PROJECT_SOURCE_DIR}/assets/*/*.json")
qt_add_resources(lblaunch_ui "lblaunch_assets"
    PREFIX "/lblaunch"
    BASE "${PROJECT_SOURCE_DIR}/assets"
    FILES ${lblaunch_svgs}
)

find_package(SDL2 REQUIRED CONFIG)

qt_add_executable(lblaunch main.cpp input/sdlcontrollers.h input/sdlcontrollers.cpp)
target_link_libraries(lblaunch PRIVATE Qt6::Core Qt6::Gui Qt6::Quick lblaunch_ui lblaunch_uiplugin SDL2::SDL2)

install(TARGETS lblaunch RUNTIME DESTINATION bin)
