#!/usr/bin/env bash
# Gera os pacotes .deb (lblaunch, lblaunch-session, lblaunch-data) em ../
# Precisa de: debhelper (sudo apt install debhelper).
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
cd "$raiz"
dpkg-buildpackage -us -uc -b
ls -1 "$raiz"/../lblaunch-*_"$(dpkg-parsechangelog -S Version)"_*.deb
