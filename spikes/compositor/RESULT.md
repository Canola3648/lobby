# Spike: the shell as the compositor (QtWaylandCompositor)

Date: 2026-12-08. Machine: i5-4590 + Intel HD 4600, Debian 13, Qt 6.8.2, Mesa 25.0.7.

## Question
cage is a kiosk compositor: it shows one app at a time in full screen and does not let
the shell draw Home on top of a game. Can lblaunch itself be the compositor on the
"weak PC" path?

## How it was tested
1. `lblaunch-spike-compositor` running straight on the tty's KMS/DRM (`QT_QPA_PLATFORM=eglfs`),
   socket `wayland-lblaunch`, with xdg-shell.
2. `lblaunch` opened as a Wayland client (`QT_QPA_PLATFORM=wayland`), playing the "game".
3. With `LBLAUNCH_SPIKE_SCREENSHOT=<dir>`, the spike saves screenshots toggling the Home layer.

## Result
- eglfs_kms starts on the HD 4600 with OpenGL ES 3.2 (Mesa crocus), 1920×1080 on HDMI, vsync 60 Hz.
- The client gets `fullscreen` and takes the whole screen; the (translucent) Home layer shows
  on top of it and goes away again, with the client alive behind it. **Feasible.**
- Global shortcuts (Super/F12) reach the compositor before the client.

## Issues found
- Input: on the tty, the eglfs libinput does not open `/dev/input/*` (user outside the `input` group).
  In the real session this comes from logind (TakeDevice): it needs integration through libseat/logind,
  or running the compositor inside cage as its only output (cage handles input and DRM).
- Still to measure: XWayland for X11 games, extra composition latency and the compositor's RAM use.

## Recommendation
On the path without Vulkan, replace "cage + shell" with "shell = QtWaylandCompositor compositor".
A simpler alternative for phase 3: cage running only the shell-compositor (cage keeps
DRM/input; the nested shell composes games and Home). On the gamescope path, Home uses
gamescope's own overlay layer.
