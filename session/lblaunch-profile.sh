# /etc/profile.d/lblaunch.sh: opens Lobby when logging into tty1 through
# automatic login (turned on with "lblaunch-autologin enable USER"). Only acts
# on tty1, for the chosen user and outside a graphical session. If Lobby exits
# with an error 3 times in a row within 1 minute, it stays in the terminal so it
# can be fixed.
if [ "$(tty 2>/dev/null)" = "/dev/tty1" ] && [ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ] \
   && [ -r /etc/lblaunch/autologin ] && [ "$(cat /etc/lblaunch/autologin)" = "$(id -un)" ] \
   && command -v lblaunch-session >/dev/null 2>&1; then
    _lblaunch_failures="/tmp/lblaunch-failures-$(id -u)"
    _lblaunch_now=$(date +%s)
    # Forgets failures older than 1 minute.
    if [ -f "$_lblaunch_failures" ] && [ $((_lblaunch_now - $(stat -c %Y "$_lblaunch_failures"))) -gt 60 ]; then
        rm -f "$_lblaunch_failures"
    fi
    if [ "$(cat "$_lblaunch_failures" 2>/dev/null || echo 0)" -ge 3 ]; then
        echo "Lobby: the environment exited with an error 3 times. Staying in the terminal."
        echo "See ~/.local/state/lblaunch/session.log. To try again: rm $_lblaunch_failures; exit"
    else
        mkdir -p "$HOME/.local/state/lblaunch"
        lblaunch-session >"$HOME/.local/state/lblaunch/session.log" 2>&1
        if [ $? -ne 0 ]; then
            echo $(( $(cat "$_lblaunch_failures" 2>/dev/null || echo 0) + 1 )) > "$_lblaunch_failures"
        else
            rm -f "$_lblaunch_failures"
        fi
        logout 2>/dev/null || exit
    fi
    unset _lblaunch_failures _lblaunch_now
fi
