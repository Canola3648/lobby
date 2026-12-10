#!/usr/bin/env bash
# Lobby build and tests for ARM64 in a Debian 13 (arm64) chroot emulated by
# qemu, on an x64 machine. Slow (everything is emulated), but does not need the device.
#
# Once, to prepare the machine (asks for the password):
#   sudo apt install mmdebstrap qemu-user-static
# Then:
#   scripts/build-arm64.sh create    creates the chroot in ~/chroots/lobby-arm64 (sudo)
#   scripts/build-arm64.sh           builds and runs the tests in build-arm64/ (sudo)
#   scripts/build-arm64.sh shell     opens a terminal inside the chroot (sudo)
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
chroot_dir="${LBLAUNCH_CHROOT_ARM64:-$HOME/chroots/lobby-arm64}"
user="$(id -un)"

# Build-Depends packages (debian/control) and what the tests need.
packages() {
    sed -n '/^Build-Depends:/,/^[A-Z]/p' "$root/debian/control" | sed '1s/^Build-Depends://;$d' \
        | tr ',' '\n' | sed 's/([^)]*)//; s/^[[:space:]]*//; s/[[:space:]]*$//' | sed 's/^debhelper-compat$/debhelper/' | grep -v '^$' | tr '\n' ','
    echo "dbus,dbus-daemon,qml6-module-qtquick-effects,qml6-module-qtwayland-compositor,qml6-module-qtqml-workerscript,qml6-module-qtquick-controls,qt6-qpa-plugins,fonts-inter"
}

mount_all() {
    for d in proc sys dev dev/pts; do
        mountpoint -q "$chroot_dir/$d" || sudo mount --bind "/$d" "$chroot_dir/$d"
    done
    sudo mkdir -p "$chroot_dir/lobby"
    mountpoint -q "$chroot_dir/lobby" || sudo mount --bind "$root" "$chroot_dir/lobby"
}
unmount_all() {
    for d in lobby dev/pts dev sys proc; do
        mountpoint -q "$chroot_dir/$d" && sudo umount "$chroot_dir/$d" || true
    done
}

case "${1:-build}" in
create)
    if [ -d "$chroot_dir" ]; then echo "Already exists: $chroot_dir"; exit 0; fi
    command -v mmdebstrap >/dev/null || { echo "Install first: sudo apt install mmdebstrap qemu-user-static"; exit 1; }
    mkdir -p "$(dirname "$chroot_dir")"
    sudo mmdebstrap --arch=arm64 --variant=apt --include="$(packages)" trixie "$chroot_dir"
    # Same user (uid) as outside, so the build files belong to them.
    sudo chroot "$chroot_dir" useradd -m -u "$(id -u)" "$user"
    echo "Chroot ready in $chroot_dir."
    ;;
shell)
    trap unmount_all EXIT
    mount_all
    sudo chroot --userspec="$user" "$chroot_dir" /bin/bash -c "cd /lobby && exec bash -l"
    ;;
build)
    [ -d "$chroot_dir" ] || { echo "Create the chroot first: scripts/build-arm64.sh create"; exit 1; }
    trap unmount_all EXIT
    mount_all
    sudo chroot --userspec="$user" "$chroot_dir" /usr/bin/env HOME="/home/$user" \
        bash -c "cd /lobby && uname -m && scripts/build-and-test.sh build-arm64"
    ;;
*)
    echo "Usage: $0 [create|build|shell]"; exit 1 ;;
esac
