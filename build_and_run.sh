#!/bin/sh
# Poly Strike — one-shot build & run for Puppy Linux TrixiePup32-Retro.
# Runs as root: no sudo anywhere.
set -e
cd "$(dirname "$0")"

install_debian() {
    echo "  trying apt..."
    if apt-get install -y --no-install-recommends \
        build-essential pkg-config libsdl2-dev libgl1-mesa-dev; then
        return 0
    fi

    # TrixiePup32 pins libdbus-1-3 to 1.16.2-2 while libsdl2-dev from trixie
    # needs 1.16.6. The apt solver cannot resolve it even with -t trixie, so
    # bypass it completely: fetch the .debs and unpack them into .vendor/root.
    # Makefile picks up those headers/libs automatically.
    echo "  apt blocked by Puppy dbus pins — unpacking SDL2 debs locally"
    apt-get install -y --no-install-recommends --allow-change-held-packages \
        build-essential pkg-config libgl1-mesa-dev || true

    mkdir -p .vendor
    (cd .vendor && apt-get -o APT::Sandbox::User=root download libsdl2-dev libsdl2-2.0-0) || true

    found=0
    for d in .vendor/*.deb; do
        [ -e "$d" ] || continue
        dpkg-deb -x "$d" .vendor/root
        found=1
    done
    if [ "$found" -eq 0 ]; then
        echo "Could not obtain SDL2. Check network or install libsdl2-dev manually."
        exit 1
    fi
    if [ ! -f .vendor/root/usr/include/SDL2/SDL.h ]; then
        echo "SDL2 headers were not extracted — check .vendor/*.deb"
        exit 1
    fi
    echo "  SDL2 unpacked into .vendor/root"
}

echo "[1/3] dependencies"
if command -v apt-get >/dev/null 2>&1; then
    apt-get update || true
    install_debian
elif command -v apk >/dev/null 2>&1; then
    apk add --no-cache build-base pkgconf sdl2-dev mesa-dev
else
    echo "Install gcc, make, pkg-config, SDL2 and Mesa GL development headers manually."
fi

echo "[2/3] make"
make clean
make

echo "[3/3] run"
./poly_strike
