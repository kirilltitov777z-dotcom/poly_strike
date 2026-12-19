#!/bin/sh
# Poly Strike — one-shot build & run for Puppy Linux TrixiePup32-Retro.
# Runs as root: no sudo anywhere.
set -e
cd "$(dirname "$0")"

echo "[1/3] dependencies"
if command -v apt-get >/dev/null 2>&1; then
    apt-get update
    apt-get install -y build-essential pkg-config libsdl2-dev libgl1-mesa-dev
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
