#!/usr/bin/env bash
# Installs Lobby straight from the source into /usr/local (no .deb) and turns on
# direct entry into Lobby from tty1 for the current user. Asks for the sudo password.
#   scripts/install-local.sh                  installs and turns on automatic login
#   scripts/install-local.sh --no-autologin   installs only
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build="$root/build-release"
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr/local -DCMAKE_INSTALL_SYSCONFDIR=/etc \
      -DLBLAUNCH_BUILD_TESTS=OFF -DLBLAUNCH_BUILD_SPIKES=OFF
cmake --build "$build"
# Leftovers of the project's old name (Aspis): automatic login and installed files.
if [ -x /usr/local/sbin/aspis-autologin ]; then
    sudo /usr/local/sbin/aspis-autologin desativar || true
fi
sudo rm -f /usr/local/bin/aspis-shell /usr/local/bin/aspis-session /usr/local/bin/aspis-browser \
           /usr/local/sbin/aspis-autologin /usr/local/share/wayland-sessions/aspis.desktop /etc/profile.d/aspis.sh
sudo rm -rf /usr/local/share/aspis /etc/aspis
sudo cmake --install "$build"
# Online service: termchatd (TermChat) as a user service, started right away.
if [ -x "$build/termchat/termchatd" ]; then
    sudo cmake --install "$build/termchat" --prefix /usr/local
    systemctl --user daemon-reload
    systemctl --user enable --now termchatd
    systemctl --user restart termchatd   # picks up the new version if it was already running
else
    echo "Warning: without libsodium-dev the online service (termchatd) was not built."
fi
if [ "${1:-}" != "--no-autologin" ]; then
    sudo /usr/local/sbin/lblaunch-autologin enable "$(id -un)"
    echo
    echo "Done. To enter now: sudo systemctl restart getty@tty1 (or reboot)."
    echo "To go back to the normal login: sudo lblaunch-autologin disable"
fi
