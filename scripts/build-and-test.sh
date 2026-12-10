#!/usr/bin/env bash
# Local Lobby build and tests (replaces cloud CI).
# Usage: scripts/build-and-test.sh [build-dir]   (default: build)
# Variables: TYPE=Debug|Release (default Debug), SPIKES=ON to build spikes/.
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
build="${1:-$root/build}"
type="${TYPE:-Debug}"
generator=()
command -v ninja >/dev/null && generator=(-G Ninja)

cmake -S "$root" -B "$build" "${generator[@]}" \
    -DCMAKE_BUILD_TYPE="$type" \
    -DLBLAUNCH_BUILD_SPIKES="${SPIKES:-OFF}"
cmake --build "$build" --parallel
ctest --test-dir "$build" --output-on-failure

echo "OK: build and tests passed ($(uname -m), $type)."
