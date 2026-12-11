# Lobby — context for Claude Code

Lobby is a console-style Linux desktop environment, inspired by the Nintendo Switch interface (HOME Menu). It runs on regular PCs and handhelds, x64 and ARM64. It is an independent product: it reuses nothing from SpartanOS.

Also read:
- `docs/ui-specification.md` — every screen and interface rule already decided.
- `docs/development-plan.md` — phases, done criteria, targets and risks.
- `mockup/*.dc.html` — navigable reference mockup (HTML). It is the official UI base; the QML code must reproduce it.
- Online mockup: https://claude.ai/artifact/LA7Bc2t5TSjdMHYvfk3GTX (still the older Portuguese version)
- Online plan: https://claude.ai/artifact/5gaCQU228izv4tFSEPieWQ

## Stack (decided)

| Layer | Choice |
|---|---|
| Base | Debian (amd64 and arm64) |
| Interface | Qt 6 + QML, logic in C++20 |
| Build | CMake |
| Graphics layer | cage for the environment on every PC (gamescope does not exist in Debian 13); optional per-game gamescope, only when installed and with full Vulkan. The shell is itself a nested compositor (QtWaylandCompositor) |
| Controllers | SDL2 (controller type/family, button labels) |
| Services | NetworkManager, PipeWire, BlueZ, UPower and logind, through QtDBus |
| Permissions | polkit; the shell is the authentication agent (polkit-qt) |
| Browser | QtWebEngine, in a separate process (`lblaunch-browser`) |
| Packages | .deb (debhelper); `lblaunch` and `lblaunch-session` per architecture, `lblaunch-data` (QML, icons, sounds) as `all` |
| CI | No cloud CI: local script `scripts/build-and-test.sh` (configures, builds and runs the tests). ARM64 tested later, on a device or in a chroot |

## Rules that cannot be broken

1. **Light:** idle shell below 150–200 MB of RAM; idle system below 400 MB; 60 fps on the weak PC; minimum GPU Intel HD 4000 through cage.
2. **x64 and ARM64:** every option exists on both architectures. A feature that depends on x64-only software (e.g. Steam) only shows where it works and disappears without an error on the other.
3. **Controller first:** everything navigable with a controller; keyboard and mouse fully supported as support.
4. **No own ISO:** Lobby is installed on top of an already configured Debian ("Lobby" session on the distro's login screen).
5. **XDG standard folders** (through `QStandardPaths`): screenshots in Pictures, videos in Videos, downloads in Downloads. No folders of its own.
6. **Nothing from Nintendo:** layout and behavior inspired by the Switch, but own icons, sounds, fonts, button glyphs, names and accent color. No asset, logo or character from Nintendo or other brands.
7. **Language:** code, identifiers, comments, logs, docs and commit messages in English. The interface is English by default, with a Brazilian Portuguese translation (`assets/i18n/pt_BR.json`) chosen from the system language. Every new interface text goes through `qsTr()` (QML) or `trUi()` (C++, `shell/i18n.h`) and gets its pt-BR entry in the JSON.

## Input

- Keyboard: Enter = confirm, Esc = back, Super = Home, arrows = navigate, Page Up/Down = L/R, F1/F2 = extra actions.
- Mouse: hovering selects, click confirms, right button goes back, the wheel scrolls lists.
- Automatic confirm by controller family: Nintendo controllers confirm with the right button (A); Xbox, PlayStation and generic ones with the bottom one. Each controller follows its own convention. Hidden option in Controllers and sensors to force the layout.
- Footer: the drawing in the left corner is the silhouette of the device in use (only the drawing, no name) and the hints swap the button by position. **The controller has priority:** with any controller connected it shows the controller (with several, the one that gave the last command, as on the Switch); keyboard and mouse (a single icon, together) only show when there is no controller. With a controller connected, typing on the physical keyboard does not open the virtual keyboard or change the footer.

## Repository layout

```
lobby/
├── shell/        # lblaunch: C++ + QML
│   ├── qml/        # screens (sections/ = Settings sections, profile/ = User page sections)
│   ├── components/ # tiles, round buttons, footer, settings rows, dialogs, user icon
│   ├── input/      # focus engine, SDL2, keyboard, mouse, glyphs per device
│   └── backends/   # NetworkManager, BlueZ, PipeWire, UPower, logind, polkit, ...
├── session/      # lblaunch-session (cage + shell), lblaunch-autologin (direct entry from tty1)
├── launcher/     # lists and opens games and apps
├── browser/      # lblaunch-browser (QtWebEngine)
├── assets/       # own icons, drawings, news channels, translations (i18n/)
├── packaging/    # apt repository (later)
├── tests/        # Qt Test and Qt Quick Test
├── scripts/      # local build and tests
├── spikes/       # throwaway feasibility tests (e.g. compositor)
└── docs/
```

## Translation

- `shell/i18n.h`: `trUi(text)` = `QCoreApplication::translate("Lobby", text)`; `JsonTranslator` loads a flat JSON object `{ "English text": "translation" }`; `uiLanguage()` reads `LBLAUNCH_LANG` or the system locale ("pt*" → `pt_BR`); `uiLocale()` for numbers, sizes and dates; `installUiTranslation(app)` loads `:/lblaunch/i18n/<lang>.json`. The browser uses the same header and JSON.
- Tests run with `LBLAUNCH_LANG=en`. Stored settings values are stable ids, never interface labels (e.g. `profile/historyVisible` = all/friends/best/nobody).
- Until December 2026 everything was in Portuguese. On startup, `migratePortugueseNames()` (shell `main.cpp`) renames the old settings keys and values in lblaunch.ini, the vault key files and caches; the browser migrates `navegador/bloquearAnuncios` and `favoritos.json`. TermChat (`third_party/termchat`, submodule) is in English upstream; changes to it are made in its own repo and the submodule is moved to the new commit. Its nickname setting key is still `apelido`.

## Next step

Phases 0 to 5 done; Phase 6 with Gallery, User page, Controllers, News, Digital cartridges and Browser. Left for the end, at the user's request: building the .deb packages (needs debhelper). Missing from Phase 6: review Power and the Shop/Shared game (still placeholder screens).

Phase 6: `SettingsScreen` is the base of split screens (`title`, `withAvatar`, `prefix` of the sections); the User page (`UserScreen.qml` + `profile/Profile*.qml`) uses it. Play time: `Library.registerTime` when the game closes, `history()`. Controllers (`ControllersScreen.qml`): `Input.controllers` (player order), `startOrder`/`finishOrder` (L + R), `rumble` (SDL does the rumble). News (`backends/news.*`): channels in `assets/news/channels.json` (local Lobby channel + RSS/Atom feeds, downloaded at most once an hour, cache in ~/.cache/lblaunch/news); `LBLAUNCH_NEWS_OFFLINE=1` in the tests. Digital cartridges (`CartridgesScreen.qml`): every installed game. Browser: `browser/` (lblaunch-browser, only builds with qt6-webengine-dev), opened by `Execution.startBrowser` in place of the game, without DISPLAY (does not start Xwayland); reads the controller through its own SDL (cursor on the stick, A clicks) and asks the shell for text over the session D-Bus (`org.lblaunch.Shell` `/Keyboard` `org.lblaunch.Keyboard.RequestText`, `backends/remotekeyboard.*`). `--open=lblaunch-browser` opens the browser on start. Controller in the browser: cursor visible from the start, confirm always clicks; `menuMode` (+ menu) and `listMode` (open <select>, becomes arrows/Enter/Esc) stop the cursor; base zoom = screen scale (150% on Full HD); full-screen video hides the bars and back leaves it. Ad blocking (on by default, `browser/blocker.*`): QWebEngineUrlRequestInterceptor with EasyList, EasyList Portuguese and EasyPrivacy (only domain rules `||x^`, `$third-party`, `@@` exceptions and `##` CSS), downloaded to ~/.cache/lblaunch/browser/lists and refreshed every 4 days; toggled in the menu. Favorites (`browser/favorites.*`): ~/.local/share/lblaunch/lblaunch-browser/favorites.json (`{ title, address }`), also shown on the start page. Clear browsing data: flag in lblaunch-browser.ini and the browser reopens itself through execv (same pid, the shell does not notice), deleting the QtWebEngine folders before starting. Browser test: `LBLAUNCH_NAV_SCRIPT="ms:action,..."` (move:x:y, scroll:dx:dy, open:url, screenshot:png, quit or a button confirm/back/l/r/up/left/plus/above/below); `LBLAUNCH_NAV_*` variables pass from the shell to the browser. One software at a time: opening another with something open first shows "Close the software in use?" (`Main.switchTo`); confirmed, it closes, waits for the exit and goes on ("Who will use" for games). Cursor in the game: the system one is blank and the compositor draws the cursor the game asks for (`WaylandCursorItem`), which hides after 5 s without moving.

Phase 4 (Settings): `shell/qml/SettingsScreen.qml` + `shell/qml/sections/Section*.qml` (one per section); backends in `shell/backends/` (Settings, Storage, Internet, Networks/NM, Bluetooth/BlueZ, Audio/wpctl, Brightness/logind, System/timedated-hostnamed-localed, Users/AccountsService, PolkitAgent = password card). D-Bus: never QDBusInterface (introspection blocks); use QDBusMessage with a timeout and check that the service is registered. Calls that go through polkit must be asynchronous (the agent is in the same process).

Phase 5 (Games and apps): `launcher/library.*` reads the .desktop files from the XDG folders (Game/Emulator category) and they become the tiles, sorted by last use. `launcher/execution.*` opens one game at a time in its own process group (close = SIGTERM, SIGKILL after 5 s), with on-demand X11: the shell reserves the display (`/tmp/.X<n>-lock` and the sockets) and only starts a rootful Xwayland (`-listenfd`) when an X11 client connects. The Xwayland window only shows if the game has no Wayland window of its own (e.g. SuperTux uses GLEW and opens X11, but draws on Wayland). The shell is a Wayland compositor nested in cage (`shell/qml/GamesCompositor.qml`, socket `wayland-lblaunch`, only created outside the tests); the game shows in Main's game layer, below the stage. "game" screen: `Input.gameMode` lets keyboard/mouse/buttons go to the game and the shell only listens to Home (press = Home; hold 500 ms = quick menu, `QuickMenu.qml`). On Home, Home or A on the tile resumes; X closes (dialog with the focus on Cancel, at the user's request; also for "Close the software in use?" when opening another). A on a closed game always opens "Who will use the software?" (`ChooseUser.qml`); + opens the Software options (`GameOptions.qml`: package/version through dpkg and apt-cache, update, per-game gamescope, delete with `pkexec apt-get remove`, saved data). Brightness without a backlight = by software (veil in Main, `Brightness.bySoftware`). Screenshot (`Input.Capture`: SDL's MISC1 button, View + LB or Print Screen, also in the game): `Captures` writes `window.grabWindow()` as PNG straight into the Pictures folder (XDG), without the brightness veil, and Main shows a notice with a thumbnail; `LBLAUNCH_SCREENSHOTS_DIR` changes the folder in the tests. Press and release = picture; hold 500 ms = `Input.CaptureHeld`: saves the last 30 s as MP4 in the Videos folder (`backends/recording.*`). With a software open (and the option in Data on), wf-recorder records the cage output (-D -r 30, VAAPI on Intel, otherwise x264 720p; output sound through the pipewire backend) into a FIFO for ffmpeg to cut into 2 s chunks in a ring ($XDG_RUNTIME_DIR/lblaunch-recording, ~40 s); saving joins them with -c copy and makes the thumbnail in ~/.cache/lblaunch/thumbnails. A mode that fails in the first 5 s falls to the next one (VAAPI+sound, VAAPI, x264+sound, x264). Without recording running, holding takes a picture. `LBLAUNCH_VIDEOS_DIR` changes the folder; `LBLAUNCH_NO_RECORDING=1` turns it off. The Gallery plays the videos (`PlayerVideo.qml`, QtMultimedia, loaded by a Loader: without qml6-module-qtmultimedia only the video stops playing): A play/pause, left/right ±5 s, L/R changes item, clicking the video pauses, clickable time bar; the viewer follows the file by its path (`viewingPath`), not by index. No automatic sleep with a game open. Background software is suspended: with Lobby in front (Home, quick menu, keyboard, password) for more than 250 ms, `Execution.suspended` sends SIGSTOP to the game group (nobody reads the controller behind it, not even whoever uses SDL/evdev directly, like the browser); it comes back with SIGCONT; closing sends SIGTERM + SIGCONT; suspended time does not count as play time. Game smaller than the screen: the ShellSurfaceItem is scaled up and centered keeping the aspect ratio; `Viewporter` (backends/viewporter.h, QWaylandViewporter exposed to QML) serves SDL's wp_viewporter. No Repeater inside the WaylandCompositor (it is not an Item): use Instantiator.

Phase 7 (local part; without an ARM64 handheld, the device test comes later): touch (Qt synthesizes the mouse; touch shows no cursor; the Home row scrolls by dragging), performance profiles (`backends/performance.*`, power-profiles-daemon/tuned-ppd on the system D-Bus, "Performance" row in the quick menu, disappears without the service; tested with a fake ppd in dbus-run-session) and `scripts/build-arm64.sh` (arm64 chroot with mmdebstrap + qemu-user-static, not run yet).

Online service (TermChat, P2P over Tor, no server; plan: https://claude.ai/artifact/GP1kHgigApRH5WQ9A5Aoxw): code in `third_party/termchat`, a git submodule of https://github.com/Canola3648/TermChat pinned to a commit (C11 + libsodium, built through ExternalProject in build/termchat when libsodium-dev is present; its tests are part of ctest; `tor_smoke` over the real Tor is run by hand). The core runs in `termchatd` (systemd user service, installed by `install-local.sh`), socket `$XDG_RUNTIME_DIR/termchat/termchatd.sock`, one JSON line per message (`third_party/termchat/docs/DAEMON.md`). In the shell, `backends/social.*` (singleton `Social`): state, friends, requests, messages; the vault (~/.termchat/<profile>, default "lobby") opens on its own with a random key (32 bytes, `$XDG_DATA_HOME/lblaunch/online/vault-key`, 0600, folder 0700): `Social.connectTo()` from the first arrival on Home and whenever termchatd comes back locked. **It never asks for a password**, at the user's request: a vault the key does not open (e.g. created before with the Linux password) stays untouched on disk and Lobby creates another one, "lobby-2", "lobby-3"... (name in `online/profile`, `Social::profileInUse`). `Input.cardOpen` (polkit card) blocks the screens below. Friends: `ProfileFriends`, `ProfileConversations`, `profile/Conversation.qml` (subscreen), `ProfileAddFriend` (ID exchanged as a .txt in Downloads or typed). User ID = `Social::shortId` of the vault key (LB- + 12 digits); "Issue new ID" disappears with a vault. User decisions: no password, connects on its own; add a friend by the full ID (tc1:...); no "appear offline"; friends see the game in progress (Phase 4, profile message); new "Conversations" section and the conversation opened from the Friend list. Tests: `tst_social` with two termchatd `--test-direct`; `LBLAUNCH_NO_SOCIAL=1`, `LBLAUNCH_TERMCHAT_SOCKET`.

Internet (`sections/SectionInternet.qml`, in the style of the user's screenshots): "Internet settings" (subscreen with Registered networks = `Networks.savedNetworks`, saved even out of range, + "Wired connection"; Found networks; signal and lock icons; check mark on the network in use; Y = Refresh; password straight into the on-screen keyboard through an invisible InputField), "Test connection" (`backends/connectiontest.*`: DNS+TCP, global IP and NAT type through STUN on stun.l.google.com and stun.cloudflare.com, download/upload on speed.cloudflare.com for up to 6 s; `LBLAUNCH_FAKE_CONNECTION_TEST=1` in the tests) and Connection status as a table (`TableRow`; MAC, band/channel through `Networks.wifiDetails`, mask, DNS from /run/NetworkManager/no-stub-resolv.conf). Subscreen: the content may have `hints` (footer) and `trigger(action)` (extra buttons).

Power (`PowerDialog.qml`): Sleep mode, and below Restart and Turn off (`SystemState.restartComputer/powerOffComputer`, asynchronous logind Reboot/PowerOff). In the tests `LBLAUNCH_NO_POWER=1` only records it (`lastPower()`): never run the test shell without it while touching Turn off.

Tests: `LBLAUNCH_NO_POLKIT=1`; `LBLAUNCH_SCREENSHOTS=<dir>` saves images from the Settings tests; `tests/data/applications` has the test game. Development: `lblaunch --screen=home` skips the lock; `--open=<.desktop id>` opens a game on start; `--sleep-after=<seconds>`; `LBLAUNCH_SCREENSHOT=<png>` + `LBLAUNCH_SCREENSHOT_MS`, `LBLAUNCH_TEST_HOME=<ms>`, `LBLAUNCH_SCRIPT="3000:HomeHeld,3500:Down"` (actions from the Input::Action enum, in ms); `LBLAUNCH_LANG=en|pt_BR` forces the language. Careful: the physical controller and PipeWire (`PIPEWIRE_RUNTIME_DIR=/run/user/1000`) are the machine's real ones. Test without a monitor: `WLR_BACKENDS=headless cage -- build/shell/lblaunch ...`. Run on the monitor: `scripts/run-on-monitor.sh`. Install and enter straight from tty1: `scripts/install-local.sh` (`lblaunch-autologin enable|disable|status`).

## Repository and build

- Public repository: https://github.com/Canola3648/lobby (remote `origin`, branch `master`; commit author: Maou). GPL-3.0. No cloud CI. Before each commit: `scripts/build-and-test.sh`. The push uses the user's credentials (Claude has none).
- Development machine: headless Debian 13 desktop, Intel Core i5-4590 with Intel HD 4600 (Haswell). It is the plan's "weak PC": cage/OpenGL ES path, no gamescope.
