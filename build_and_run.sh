#!/bin/sh
# Poly Strike — one-shot build & run for Puppy Linux TrixiePup32-Retro.
# Runs as root: no sudo anywhere.
#
# Fast path: grab the ready-made 32-bit binary from the GitHub release
# (~100 KB, no apt, no dev packages, no .deb downloads). Fall back to a
# local build when there's no network or you force it with INSTALL=local.
set -e
cd "$(dirname "$0")"

REPO="kirilltitov777z-dotcom/poly_strike"
BIN="polystrike"
URL="https://github.com/$REPO/releases/latest/download/$BIN"

is_i386_elf() {
    # file(1) prints either "Intel 80386" or "Intel i386" depending on
    # version — match on the ELF class only, so the fast path always fires.
    if command -v file >/dev/null 2>&1 && file "$1" 2>/dev/null | grep -q 'ELF 32-bit'; then
        return 0
    fi
    # BusyBox Puppy may have no file(1): check ELF magic + 32-bit class byte.
    set -- $(od -An -tu1 -N5 "$1" 2>/dev/null)
    [ "$1" = 127 ] && [ "$2" = 69 ] && [ "$3" = 76 ] && [ "$4" = 70 ] && [ "$5" = 1 ]
}

build_locally() {
    echo "[dep] installing build dependencies locally"
    if command -v apt-get >/dev/null 2>&1; then
        apt-get update || true
        install_debian
    elif command -v apk >/dev/null 2>&1; then
        apk add --no-cache build-base pkgconf sdl2-dev mesa-dev
    else
        echo "Install gcc, make, pkg-config, SDL2 and Mesa GL development headers manually."
    fi

    echo "[make] compiling"
    make clean
    make
}

install_debian() {
    if [ -f /usr/include/SDL2/SDL.h ]; then
        echo "  system SDL2 headers present — no download needed"
        return 0
    fi

    echo "  trying apt..."
    if apt-get install -y --no-install-recommends \
        build-essential pkg-config libc6-dev libsdl2-dev libgl1-mesa-dev; then
        return 0
    fi

    # TrixiePup32 pins libdbus-1-3 to 1.16.2-2 while libsdl2-dev from trixie
    # needs 1.16.6. The apt solver cannot resolve it even with -t trixie, so
    # bypass it completely: fetch the .debs and unpack them into .vendor/root.
    # Makefile picks up those headers/libs automatically.
    echo "  apt blocked by Puppy dbus pins — unpacking SDL2 debs locally"
    apt-get install -y --no-install-recommends --allow-change-held-packages \
        build-essential pkg-config libgl1-mesa-dev || true

    # Only the -dev package is needed (1.1 MB instead of 1.8 MB): its
    # libSDL2.so symlink is repointed at the SDL2 runtime already on Puppy.
    ARCH=$(dpkg --print-architecture 2>/dev/null || echo i386)
    SYSLIB="/usr/lib/${ARCH}-linux-gnu/libSDL2-2.0.so.0"
    VLIB=".vendor/root/usr/lib/${ARCH}-linux-gnu"
    mkdir -p .vendor "$VLIB"

    # libc6-dev + linux-libc-dev give sys/types.h and crt objects; Puppy's
    # build-essential meta does not always pull them in.
    (cd .vendor && apt-get -o APT::Sandbox::User=root download \
        libsdl2-dev libc6-dev linux-libc-dev) || true

    found=0
    for d in .vendor/*.deb; do
        [ -e "$d" ] || continue
        dpkg-deb -x "$d" .vendor/root
        found=1
    done
    if [ "$found" -eq 0 ] || [ ! -f .vendor/root/usr/include/SDL2/SDL.h ]; then
        echo "Could not obtain SDL2 headers. Check network or install libsdl2-dev manually."
        exit 1
    fi
    if [ ! -f ".vendor/root/usr/include/${ARCH}-linux-gnu/sys/types.h" ]; then
        echo "  libc headers missing — downloading libc6-dev"
        (cd .vendor && apt-get -o APT::Sandbox::User=root download libc6-dev linux-libc-dev) || true
        for d in .vendor/*.deb; do dpkg-deb -x "$d" .vendor/root; done
    fi

    if [ -e "$SYSLIB" ]; then
        ln -sfn "$SYSLIB" "$VLIB/libSDL2.so"
    else
        echo "  SDL2 runtime missing — fetching it too"
        (cd .vendor && apt-get -o APT::Sandbox::User=root download libsdl2-2.0-0) || true
        for d in .vendor/*.deb; do dpkg-deb -x "$d" .vendor/root; done
    fi
    echo "  SDL2 unpacked into .vendor/root ($(du -sh .vendor 2>/dev/null | cut -f1))"
}

echo "[1/3] binary"
if [ "$INSTALL" = "local" ]; then
    build_locally
elif is_i386_elf "./$BIN"; then
    echo "  готовый i386-бинарник уже лежит рядом — ничего не качаем"
else
    rm -f "$BIN.new"
    if command -v curl >/dev/null 2>&1 && \
       curl -fsSL --max-time 120 -o "$BIN.new" "$URL" && \
       is_i386_elf "$BIN.new"; then
        mv "$BIN.new" "$BIN"
        chmod +x "$BIN"
        echo "  скачано готовое: $(du -h "$BIN" | cut -f1) — без apt и dev-пакетов"
    else
        rm -f "$BIN.new"
        echo "  готового бинарника нет (нет сети или релиза) — собираю локально"
        build_locally
    fi
fi

echo "[3/3] run"
./"$BIN"
