# /etc/profile.d/lblaunch.sh: abre o Lobby ao entrar no tty1 pelo login
# automático (ligado com "lblaunch-autologin ativar USUARIO").
# Só age no tty1, para o usuário marcado e fora de uma sessão gráfica.
# Se o Lobby fechar com erro 3 vezes seguidas em menos de 1 minuto, fica
# no terminal para dar para consertar.
if [ "$(tty 2>/dev/null)" = "/dev/tty1" ] && [ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ] \
   && [ -r /etc/lblaunch/autologin ] && [ "$(cat /etc/lblaunch/autologin)" = "$(id -un)" ] \
   && command -v lblaunch-session >/dev/null 2>&1; then
    _lblaunch_falhas="/tmp/lblaunch-falhas-$(id -u)"
    _lblaunch_agora=$(date +%s)
    # Esquece falhas com mais de 1 minuto.
    if [ -f "$_lblaunch_falhas" ] && [ $((_lblaunch_agora - $(stat -c %Y "$_lblaunch_falhas"))) -gt 60 ]; then
        rm -f "$_lblaunch_falhas"
    fi
    if [ "$(cat "$_lblaunch_falhas" 2>/dev/null || echo 0)" -ge 3 ]; then
        echo "Lobby: o ambiente fechou com erro 3 vezes. Ficando no terminal."
        echo "Veja ~/.local/state/lblaunch/sessao.log. Para tentar de novo: rm $_lblaunch_falhas; exit"
    else
        mkdir -p "$HOME/.local/state/lblaunch"
        lblaunch-session >"$HOME/.local/state/lblaunch/sessao.log" 2>&1
        if [ $? -ne 0 ]; then
            echo $(( $(cat "$_lblaunch_falhas" 2>/dev/null || echo 0) + 1 )) > "$_lblaunch_falhas"
        else
            rm -f "$_lblaunch_falhas"
        fi
        logout 2>/dev/null || exit
    fi
    unset _lblaunch_falhas _lblaunch_agora
fi
