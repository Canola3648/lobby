#!/usr/bin/env bash
# Instala o Aspis direto do código em /usr/local (sem .deb) e liga a entrada
# direta no Aspis pelo tty1 para o usuário atual. Pede a senha do sudo.
#   scripts/instalar-local.sh            instala e liga o login automático
#   scripts/instalar-local.sh --sem-autologin   só instala
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
build="$raiz/build-release"
cmake -S "$raiz" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=/usr/local -DCMAKE_INSTALL_SYSCONFDIR=/etc \
      -DASPIS_BUILD_TESTS=OFF -DASPIS_BUILD_SPIKES=OFF
cmake --build "$build"
sudo cmake --install "$build"
if [ "${1:-}" != "--sem-autologin" ]; then
    sudo /usr/local/sbin/aspis-autologin ativar "$(id -un)"
    echo
    echo "Pronto. Para entrar agora: sudo systemctl restart getty@tty1 (ou reinicie)."
    echo "Para voltar ao login normal: sudo aspis-autologin desativar"
fi
