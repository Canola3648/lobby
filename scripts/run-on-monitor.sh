#!/usr/bin/env bash
# Opens lblaunch straight on the monitor (KMS/DRM), without X or Wayland. Run it
# on the machine's tty. Ctrl+Alt+Backspace closes it. Needs the user in the
# "input" group for keyboard, mouse and controllers.
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
# Only one Lobby at a time holds the monitor (DRM) and the wayland-lblaunch socket.
if pgrep -x lblaunch >/dev/null; then
    echo "Lobby is already running (probably the automatic login one on tty1)." >&2
    echo "To test the new version, install it and restart Lobby on tty1:" >&2
    echo "    scripts/install-local.sh --no-autologin && sudo systemctl restart getty@tty1" >&2
    echo "Or close Lobby there before running this script." >&2
    exit 1
fi
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-eglfs}"
export QT_LOGGING_RULES="${QT_LOGGING_RULES:-lblaunch.controllers=true}"
exec "$root/build/shell/lblaunch" "$@"
