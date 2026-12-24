#!/bin/sh
# Native Linux build of the shared SDL2 desktop frontend.
# Run from any directory; output is always build/linux/s3k-sdl.
set -eu

if [ "$(uname -s)" != Linux ]; then
    echo 'Error: run this script in Linux (including WSL), not MSYS2.' >&2
    exit 1
fi

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT"
OUT="$ROOT/build/linux"

# Prefer native Linux tools over Windows tools imported into WSL's PATH.
if [ -z "${CC:-}" ]; then
    if [ -x /usr/bin/cc ]; then CC=/usr/bin/cc; else CC=cc; fi
fi
if [ -z "${SDL2_CONFIG:-}" ]; then
    if [ -x /usr/bin/sdl2-config ]; then
        SDL2_CONFIG=/usr/bin/sdl2-config
    else
        SDL2_CONFIG=sdl2-config
    fi
fi

if ! command -v "$CC" >/dev/null 2>&1; then
    echo 'Error: no C compiler found. Install build-essential (Debian/Ubuntu).' >&2
    exit 1
fi
if ! command -v "$SDL2_CONFIG" >/dev/null 2>&1; then
    echo 'Error: SDL2 development files not found. Install libsdl2-dev (Debian/Ubuntu).' >&2
    exit 1
fi
if ! SDL_VERSION=$("$SDL2_CONFIG" --version); then
    echo 'Error: sdl2-config is not usable. Check that it is the native Linux copy.' >&2
    exit 1
fi
case "$SDL_VERSION" in
    2.*) ;;
    *) echo "Error: expected SDL2, found $SDL_VERSION" >&2; exit 1 ;;
esac
SDL_CFLAGS=$("$SDL2_CONFIG" --cflags)
SDL_LIBS=$("$SDL2_CONFIG" --libs)

# Compile every current native module except the inspector's separate main().
set --
for source in src/*.c; do
    [ "$source" = src/main.c ] || set -- "$@" "$source"
done
set -- "$@" platform/sdl/s3k_sdl.c

mkdir -p "$OUT"
# Keep the last successful build intact if compilation or linking fails.
TMP=$(mktemp "$OUT/.s3k-sdl.XXXXXX")
trap 'rm -f -- "$TMP"' 0
trap 'exit 1' HUP INT TERM

echo "Building native Linux $(uname -m) with SDL $SDL_VERSION..."
# SDL flags are intentionally word-split, as emitted by sdl2-config.
"$CC" -O2 -std=gnu11 -Iinclude $SDL_CFLAGS "$@" -o "$TMP" $SDL_LIBS -lm
chmod +x "$TMP"
mv -f -- "$TMP" "$OUT/s3k-sdl"
# The Sonic Jam layouts (LEVEL LAYOUTS), which the game reads beside itself.
mkdir -p "$OUT/jam"
cp build/jam/normal.lay build/jam/easy.lay "$OUT/jam/"

echo "Built: $OUT/s3k-sdl"
echo 'Run with your own supported ROM: ./build/linux/s3k-sdl /path/to/rom.md'
