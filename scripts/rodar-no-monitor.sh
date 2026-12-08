#!/usr/bin/env bash
# Abre o lblaunch direto no monitor (KMS/DRM), sem X nem Wayland.
# Rodar no tty da máquina. Ctrl+Alt+Backspace fecha.
# Precisa do usuário no grupo "input" para teclado, mouse e controles.
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
# Só um Lobby por vez segura o monitor (DRM) e o socket wayland-lblaunch.
if pgrep -x lblaunch >/dev/null; then
    echo "O Lobby já está rodando (provavelmente o do login automático no tty1)." >&2
    echo "Para testar a versão nova, instale e reinicie o Lobby do tty1:" >&2
    echo "    scripts/instalar-local.sh --sem-autologin && sudo systemctl restart getty@tty1" >&2
    echo "Ou feche o Lobby de lá antes de rodar este script." >&2
    exit 1
fi
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-eglfs}"
export QT_LOGGING_RULES="${QT_LOGGING_RULES:-lblaunch.controles=true}"
exec "$raiz/build/shell/lblaunch" "$@"
