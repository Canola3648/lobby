#!/usr/bin/env bash
# Instala o Lobby direto do código em /usr/local (sem .deb) e liga a entrada
# direta no Lobby pelo tty1 para o usuário atual. Pede a senha do sudo.
#   scripts/instalar-local.sh            instala e liga o login automático
#   scripts/instalar-local.sh --sem-autologin   só instala
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
build="$raiz/build-release"
cmake -S "$raiz" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr/local -DCMAKE_INSTALL_SYSCONFDIR=/etc \
      -DLBLAUNCH_BUILD_TESTS=OFF -DLBLAUNCH_BUILD_SPIKES=OFF
cmake --build "$build"
# Restos do nome antigo do projeto (Aspis): login automático e arquivos instalados.
if [ -x /usr/local/sbin/aspis-autologin ]; then
    sudo /usr/local/sbin/aspis-autologin desativar || true
fi
sudo rm -f /usr/local/bin/aspis-shell /usr/local/bin/aspis-session /usr/local/bin/aspis-browser \
           /usr/local/sbin/aspis-autologin /usr/local/share/wayland-sessions/aspis.desktop /etc/profile.d/aspis.sh
sudo rm -rf /usr/local/share/aspis /etc/aspis
sudo cmake --install "$build"
# Serviço online: termchatd (TermChat) como serviço do usuário, ligado já.
if [ -x "$build/termchat/termchatd" ]; then
    sudo cmake --install "$build/termchat" --prefix /usr/local
    systemctl --user daemon-reload
    systemctl --user enable --now termchatd
    systemctl --user restart termchatd   # pega a versão nova se já rodava
else
    echo "Aviso: sem libsodium-dev o Serviço online (termchatd) não foi compilado."
fi
if [ "${1:-}" != "--sem-autologin" ]; then
    sudo /usr/local/sbin/lblaunch-autologin ativar "$(id -un)"
    echo
    echo "Pronto. Para entrar agora: sudo systemctl restart getty@tty1 (ou reinicie)."
    echo "Para voltar ao login normal: sudo lblaunch-autologin desativar"
fi
