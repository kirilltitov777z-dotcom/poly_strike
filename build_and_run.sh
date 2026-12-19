#!/bin/sh
# Poly Strike — one-shot build & run for Puppy Linux TrixiePup32-Retro.
# Runs as root: no sudo anywhere.
set -e
cd "$(dirname "$0")"

install_debian() {
    # TrixiePup pins several packages (notably libdbus-1-3) to its own older
    # builds. libsdl2-dev from Debian trixie needs the trixie dbus versions,
    # so target the release explicitly and allow held packages to move.
    echo "  trying trixie packages..."
    if apt-get -t trixie install -y --no-install-recommends \
        --allow-change-held-packages \
        build-essential pkg-config libsdl2-dev libgl1-mesa-dev; then
        return 0
    fi

    echo "  dbus pin conflict — forcing trixie dbus versions first"
    DBUS_VER=$(apt-cache madison libdbus-1-3 2>/dev/null | grep -m1 trixie | awk '{print $3}')
    if [ -n "$DBUS_VER" ]; then
        apt-get -t trixie install -y --no-install-recommends \
            --allow-change-held-packages \
            "libdbus-1-3=$DBUS_VER" "libdbus-1-dev=$DBUS_VER"
    else
        apt-get -t trixie install -y --no-install-recommends \
            --allow-change-held-packages libdbus-1-3 libdbus-1-dev
    fi

    apt-get -t trixie install -y --no-install-recommends \
        --allow-change-held-packages \
        build-essential pkg-config libsdl2-dev libgl1-mesa-dev
}

echo "[1/3] dependencies"
if command -v apt-get >/dev/null 2>&1; then
    apt-get update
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
