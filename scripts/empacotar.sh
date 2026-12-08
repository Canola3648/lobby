#!/usr/bin/env bash
# Gera os pacotes .deb (aspis-shell, aspis-session, aspis-data) em ../
# Precisa de: debhelper (sudo apt install debhelper).
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
cd "$raiz"
dpkg-buildpackage -us -uc -b
ls -1 "$raiz"/../aspis-*_"$(dpkg-parsechangelog -S Version)"_*.deb
