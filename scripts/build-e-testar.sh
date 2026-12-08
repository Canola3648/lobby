#!/usr/bin/env bash
# Build e testes locais do Lobby (substitui o CI na nuvem).
# Uso: scripts/build-e-testar.sh [pasta-de-build]   (padrão: build)
# Variáveis: TIPO=Debug|Release (padrão Debug), SPIKES=ON para compilar spikes/.
set -euo pipefail

raiz="$(cd "$(dirname "$0")/.." && pwd)"
build="${1:-$raiz/build}"
tipo="${TIPO:-Debug}"
gerador=()
command -v ninja >/dev/null && gerador=(-G Ninja)

cmake -S "$raiz" -B "$build" "${gerador[@]}" \
    -DCMAKE_BUILD_TYPE="$tipo" \
    -DLBLAUNCH_BUILD_SPIKES="${SPIKES:-OFF}"
cmake --build "$build" --parallel
ctest --test-dir "$build" --output-on-failure

echo "OK: build e testes passaram ($(uname -m), $tipo)."
