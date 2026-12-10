#!/usr/bin/env bash
# Builds the .deb packages (lblaunch, lblaunch-session, lblaunch-data) in ../
# Needs: debhelper (sudo apt install debhelper).
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
dpkg-buildpackage -us -uc -b
ls -1 "$root"/../lblaunch-*_"$(dpkg-parsechangelog -S Version)"_*.deb
