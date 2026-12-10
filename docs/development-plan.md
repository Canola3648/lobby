# Lobby — development plan

Online version (with an architecture diagram): https://claude.ai/artifact/5gaCQU228izv4tFSEPieWQ

## Architecture

- **lblaunch-session:** starts cage and runs the shell inside it, on any PC. gamescope does not exist in Debian 13; when it is installed and has full Vulkan, it is used per game only, by the launcher. Entry: "Lobby" session on the distro's login screen or automatic login on tty1 (`lblaunch-autologin enable USER`).
- **lblaunch (Qt 6 + QML):** QML screens; input (focus engine, SDL2, keyboard, mouse, glyphs per controller); backends (D-Bus bridge to the services); launcher (lists and opens games and apps inside the same graphics layer).
- **System services:** NetworkManager, PipeWire, BlueZ, UPower and logind, polkit.
- **Games and apps:** Steam (x64 only), Flatpak, emulators, native games.
- **Base:** Debian amd64 and arm64, the distro's kernel and drivers.

## Phases

Each phase only starts when the done criterion of the previous one is met. The interface first runs in a desktop window and only becomes the system session in phase 3.

| Phase | Deliverables | Done criterion |
|---|---|---|
| 0. Foundation | Repository, CMake, empty Qt 6/QML app at 1280×720, local build and test script | `lblaunch` opens on Debian and `scripts/build-and-test.sh` passes (ARM64 checked later) |
| 1. Navigation and input | Focus engine, controllers through SDL2, keyboard, mouse, automatic confirm/back swap by controller family, footer with drawing and glyphs per device (controller has priority) | Navigate a test screen with Xbox, PlayStation and Nintendo controllers and with keyboard and mouse, with the footer changing on its own |
| 2. Lock and Home | Lock screen, Home with 12 tiles and Netflix-style scrolling, 9 shortcuts, status bar with real time, Wi-Fi and battery | Both screens match the mockup, with all three input types |
| 3. System session | "Lobby" session on the distro's login screen, GPU detection (gamescope/cage), first boot (welcome, administrator, profile), .deb package | Install the package on an already configured Debian and go straight into Lobby, on a strong PC and a weak one |
| 4. Settings | The 16 sections tied to the real services | Each option really changes the system and survives a reboot |
| 5. Games and apps | Library on the tiles, opening/closing games, Home button over the game, quick menu | Open a game from Home, go back with Home and resume the game |
| 6. Remaining screens | Browser, User page, Gallery with real screenshots, Controllers, Digital cartridges (local), Power, News | Every mockup screen exists in the real Lobby |
| 7. ARM64 and handhelds | ARM64 package tested on a handheld with Debian ARM64 (Retroid Pocket 6 or AYN Odin 2), touch, performance profiles | Lobby opens on the handheld and navigates with the built-in controls |
| 8. Beta | apt repository, updates, failure recovery, tests on several PCs | Install, update and use it every day without a terminal |

## Users and permissions

- The first user is the administrator. Updates and system packages ask for their password on an iOS-style card (the shell's own polkit agent); a wrong password shakes the card.
- If the distro user is not in the sudo group (Debian with a root password set), the first boot offers to make them an administrator, asking for the root password once.

## Performance targets

| Measure | Target |
|---|---|
| RAM of the idle shell | Below 150 to 200 MB |
| RAM of the idle system | Below 400 MB |
| Animations | 60 fps on the weak PC |
| Boot to the lock screen | Below 15 s on an SSD |
| Waking from sleep mode | Below 2 s |
| Minimum GPU | Intel HD 4000 or equivalent (cage) |

Test machines: weak PC (x64, cage), mid PC with a dedicated GPU (x64, gamescope), Steam Deck-like AMD handheld (x64), Retroid Pocket 6 or AYN Odin 2 (ARM64, phase 7).

## Risks

| Risk | How to reduce it |
|---|---|
| ARM kernels and drivers vary per device | Start with devices ROCKNIX already supports |
| gamescope does not run without Vulkan | Detect it at boot and fall back to cage |
| Generic controllers identify themselves wrongly | Hidden option to force the layout |
| Games that do not run inside gamescope | Exception list that opens the game outside it |
| Visual similarity to the Switch | Own icons, sounds, fonts, glyphs and colors; no Nintendo assets |
| Large scope | Each phase delivers something usable |

## Open questions

- [ ] What feeds "Featured" and News (proposal: an RSS/Atom feed per channel, with the official "Lobby News" channel).
- [ ] What the Shop, the online service and the Digital cartridges will be on Linux.
- [ ] Whether the Shop, the online service and the support code stay on Home, in Notifications and in News.
- [ ] Screens missing from the mockup: Browser, Shop, Shared game, blocked users, quick menu, iOS-style password card, user selection.

## Notes for later

- [x] (done: the compositor scales up a surface smaller than the screen, centered and undistorted, and has wp_viewporter for SDL games that change resolution; still to be checked on the monitor) Game resolution equal to the monitor's, maybe as a software option (tile Options). When the game runs at a resolution below the monitor's (e.g. SuperTux below 1920×1080), its window is smaller than the screen and borders show, like a square; it goes away when the game is put in Full HD and does not show in the screenshot. Likely path: the compositor scales the game surface to fill the screen, keeping the aspect ratio (or uses per-game gamescope).
- [x] Video capture: holding the capture button records the last 30 s.
- [ ] Other users in "Who will use the software?" (today only the session user).
