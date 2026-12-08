# /etc/profile.d/aspis.sh: abre o Aspis ao entrar no tty1 pelo login
# automático (ligado com "aspis-autologin ativar USUARIO").
# Só age no tty1, para o usuário marcado e fora de uma sessão gráfica.
# Se o Aspis fechar com erro 3 vezes seguidas em menos de 1 minuto, fica
# no terminal para dar para consertar.
if [ "$(tty 2>/dev/null)" = "/dev/tty1" ] && [ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ] \
   && [ -r /etc/aspis/autologin ] && [ "$(cat /etc/aspis/autologin)" = "$(id -un)" ] \
   && command -v aspis-session >/dev/null 2>&1; then
    _aspis_falhas="/tmp/aspis-falhas-$(id -u)"
    _aspis_agora=$(date +%s)
    # Esquece falhas com mais de 1 minuto.
    if [ -f "$_aspis_falhas" ] && [ $((_aspis_agora - $(stat -c %Y "$_aspis_falhas"))) -gt 60 ]; then
        rm -f "$_aspis_falhas"
    fi
    if [ "$(cat "$_aspis_falhas" 2>/dev/null || echo 0)" -ge 3 ]; then
        echo "Aspis: o ambiente fechou com erro 3 vezes. Ficando no terminal."
        echo "Veja ~/.local/state/aspis/sessao.log. Para tentar de novo: rm $_aspis_falhas; exit"
    else
        mkdir -p "$HOME/.local/state/aspis"
        aspis-session >"$HOME/.local/state/aspis/sessao.log" 2>&1
        if [ $? -ne 0 ]; then
            echo $(( $(cat "$_aspis_falhas" 2>/dev/null || echo 0) + 1 )) > "$_aspis_falhas"
        else
            rm -f "$_aspis_falhas"
        fi
        logout 2>/dev/null || exit
    fi
    unset _aspis_falhas _aspis_agora
fi
