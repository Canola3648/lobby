#!/usr/bin/env bash
# Abre o aspis-shell direto no monitor (KMS/DRM), sem X nem Wayland.
# Rodar no tty da máquina. Ctrl+Alt+Backspace fecha.
# Precisa do usuário no grupo "input" para teclado, mouse e controles.
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
export QT_QPA_PLATFORM="${QT_QPA_PLATFORM:-eglfs}"
export QT_LOGGING_RULES="${QT_LOGGING_RULES:-aspis.controles=true}"
exec "$raiz/build/shell/aspis-shell" "$@"
