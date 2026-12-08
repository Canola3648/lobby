#!/usr/bin/env bash
# Build e testes do Lobby para ARM64 num chroot Debian 13 (arm64) emulado
# pelo qemu, numa máquina x64. Lento (tudo emulado), mas não precisa do aparelho.
#
# Uma vez, para preparar a máquina (pede senha):
#   sudo apt install mmdebstrap qemu-user-static
# Depois:
#   scripts/build-arm64.sh criar     cria o chroot em ~/chroots/lobby-arm64 (sudo)
#   scripts/build-arm64.sh           compila e roda os testes em build-arm64/ (sudo)
#   scripts/build-arm64.sh shell     abre um terminal dentro do chroot (sudo)
set -euo pipefail
raiz="$(cd "$(dirname "$0")/.." && pwd)"
chroot_dir="${LBLAUNCH_CHROOT_ARM64:-$HOME/chroots/lobby-arm64}"
usuario="$(id -un)"

# Pacotes do Build-Depends (debian/control) e o que os testes precisam.
pacotes() {
    sed -n '/^Build-Depends:/,/^[A-Z]/p' "$raiz/debian/control" | sed '1s/^Build-Depends://;$d' \
        | tr ',' '\n' | sed 's/([^)]*)//; s/^[[:space:]]*//; s/[[:space:]]*$//' | sed 's/^debhelper-compat$/debhelper/' | grep -v '^$' | tr '\n' ','
    echo "dbus,dbus-daemon,qml6-module-qtquick-effects,qml6-module-qtwayland-compositor,qml6-module-qtqml-workerscript,qml6-module-qtquick-controls,qt6-qpa-plugins,fonts-inter"
}

montar() {
    for d in proc sys dev dev/pts; do
        mountpoint -q "$chroot_dir/$d" || sudo mount --bind "/$d" "$chroot_dir/$d"
    done
    sudo mkdir -p "$chroot_dir/lobby"
    mountpoint -q "$chroot_dir/lobby" || sudo mount --bind "$raiz" "$chroot_dir/lobby"
}
desmontar() {
    for d in lobby dev/pts dev sys proc; do
        mountpoint -q "$chroot_dir/$d" && sudo umount "$chroot_dir/$d" || true
    done
}

case "${1:-build}" in
criar)
    if [ -d "$chroot_dir" ]; then echo "Já existe: $chroot_dir"; exit 0; fi
    command -v mmdebstrap >/dev/null || { echo "Instale antes: sudo apt install mmdebstrap qemu-user-static"; exit 1; }
    mkdir -p "$(dirname "$chroot_dir")"
    sudo mmdebstrap --arch=arm64 --variant=apt --include="$(pacotes)" trixie "$chroot_dir"
    # Mesmo usuário (uid) de fora, para os arquivos do build serem dele.
    sudo chroot "$chroot_dir" useradd -m -u "$(id -u)" "$usuario"
    echo "Chroot pronto em $chroot_dir."
    ;;
shell)
    trap desmontar EXIT
    montar
    sudo chroot --userspec="$usuario" "$chroot_dir" /bin/bash -c "cd /lobby && exec bash -l"
    ;;
build)
    [ -d "$chroot_dir" ] || { echo "Crie o chroot antes: scripts/build-arm64.sh criar"; exit 1; }
    trap desmontar EXIT
    montar
    sudo chroot --userspec="$usuario" "$chroot_dir" /usr/bin/env HOME="/home/$usuario" \
        bash -c "cd /lobby && uname -m && scripts/build-e-testar.sh build-arm64"
    ;;
*)
    echo "Uso: $0 [criar|build|shell]"; exit 1 ;;
esac
