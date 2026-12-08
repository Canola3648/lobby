#!/usr/bin/env bash
# Abre o aspis-shell direto no monitor (KMS/DRM), sem X nem Wayland.
# Rodar no tty da máquina. Ctrl+Alt+Backspace fecha.
# Precisa do usuário no grupo "input" para teclado, mouse e controles.
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
# Só um Aspis por vez segura o monitor (DRM) e o socket wayland-aspis.
if pgrep -x aspis-shell >/dev/null; then
    echo "O Aspis já está rodando (provavelmente o do login automático no tty1)." >&2
    echo "Para testar a versão nova, instale e reinicie o Aspis do tty1:" >&2
    echo "    scripts/instalar-local.sh --sem-autologin && sudo systemctl restart getty@tty1" >&2
    echo "Ou feche o Aspis de lá antes de rodar este script." >&2
    exit 1
fi
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-eglfs}"
export QT_LOGGING_RULES="${QT_LOGGING_RULES:-aspis.controles=true}"
exec "$raiz/build/shell/aspis-shell" "$@"
