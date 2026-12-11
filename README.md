# Lobby

*English · [Português](README.pt-BR.md)*

A console-style desktop environment for Linux. Turn on the PC and land on a
home screen with your games and apps, built to be used with a gamepad
(keyboard and mouse work too). Runs on regular PCs and handhelds, x64 and
ARM64, on top of an existing Debian install.

![Lobby home screen](docs/screenshots/home.png)

## Features

- **Home screen** with the installed games and apps (read from the system's
  `.desktop` files), sorted by last use, with round shortcuts below.
- **One app at a time**, like a console: the game runs inside Lobby (the shell
  is a Wayland compositor), gets suspended when you go back to the home screen
  and resumes where it left off. X11 games get an on-demand Xwayland.
- **Gamepad first**: confirm and back follow each controller's convention
  (Xbox, PlayStation, generic), the right button glyphs in the footer, its own
  on-screen keyboard, rumble and player order.
- **Full system settings**: Wi-Fi and Ethernet (NetworkManager), connection
  test with NAT type and speed, Bluetooth, sound (PipeWire), brightness, date
  and time, users, storage, performance profiles, airplane mode.
- **Screenshots and clips**: one button takes a screenshot; holding it saves
  the last 30 seconds as video. The Gallery shows and plays everything.
- **Web browser** usable with a gamepad (QtWebEngine), with ad blocking and
  bookmarks.
- **Serverless online service**: friends and chat, peer to peer over Tor
  (TermChat), end-to-end encrypted. Connects on its own at startup.
- **Languages**: English, plus a Brazilian Portuguese translation picked
  from the system language (or `LBLAUNCH_LANG=pt_BR`).
- **News** (RSS/Atom feeds), user page with play time, quick menu, sleep mode,
  restart and power off.

## Principles

- **Lightweight**: idle shell under ~200 MB of RAM and 60 fps on Intel HD 4000
  graphics.
- **x64 and ARM64**: anything that only exists on one architecture is hidden
  on the other, without errors.
- **No custom ISO**: installs on top of Debian and shows up as the "Lobby"
  session on the login screen (or boots straight into it from tty1).
- **Standard user folders**: screenshots in Pictures, videos in Videos,
  downloads in Downloads.
- The interface is currently in Brazilian Portuguese.

## Supported distributions

For now Lobby is developed and tested only on Debian (13 "trixie", amd64 and
arm64), and the packages are built for it. Support for other distributions is
possible in the future, since the stack (Qt 6, cage, SDL2, systemd/logind,
NetworkManager, PipeWire, BlueZ) is common across Linux.

## Technology

Qt 6 + QML with C++20 logic, CMake, cage as the base compositor, SDL2 for
gamepads, and the standard Linux services over D-Bus (NetworkManager, BlueZ,
PipeWire, UPower, logind, polkit, AccountsService).

## Build and install (Debian 13)

Clone with the TermChat submodule:

```sh
git clone --recursive https://github.com/Canola3648/lobby.git
# already cloned: git submodule update --init
```

Build dependencies:

```sh
sudo apt install cmake ninja-build pkgconf qt6-base-dev qt6-declarative-dev \
  qt6-wayland-dev libsdl2-dev libdrm-dev libpolkit-qt6-1-dev libcrypt-dev \
  qml6-module-qtquick qml6-module-qtquick-window qml6-module-qttest \
  qml6-module-qtquick-shapes qml6-module-qtquick-effects \
  qml6-module-qtwayland-compositor qml6-module-qtmultimedia qt6-svg-plugins \
  cage
# optional: web browser and online service
sudo apt install qt6-webengine-dev libsodium-dev tor
```

Build and run the tests:

```sh
scripts/build-and-test.sh
```

Install to `/usr/local` and boot straight into Lobby from tty1:

```sh
scripts/install-local.sh                     # or --no-autologin
sudo systemctl restart getty@tty1
```

To try it without a monitor: `WLR_BACKENDS=headless cage -- build/shell/lblaunch --screen=home`.

## Layout

| Folder | Contents |
|---|---|
| `shell/` | `lblaunch`: QML screens, input (gamepads, focus) and D-Bus backends |
| `launcher/` | game and app library, launching and suspending |
| `browser/` | the `lblaunch-browser` web browser |
| `session/` | cage session and tty1 autologin |
| `third_party/termchat/` | [TermChat](https://github.com/Canola3648/TermChat) (git submodule), the core of the online service (`termchatd`) |
| `assets/` | Lobby's own icons and drawings |
| `tests/` | tests (Qt Test and Qt Quick Test) |
| `docs/` | interface specification and development plan |

## License

Lobby is free software, released under the **GNU General Public License,
version 3** or later. See [LICENSE](LICENSE). TermChat
(`third_party/termchat`), by the same author, uses the same license; the
SQLite bundled with it is in the public domain.

Lobby is an independent project. Its layout and behavior are inspired by
video game consoles, but its icons, sounds, fonts, glyphs and names are its
own. It is not affiliated with Nintendo or any other manufacturer and does not
use any of their trademarks, logos or characters.
