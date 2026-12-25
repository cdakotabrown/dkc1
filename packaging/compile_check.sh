#!/bin/sh
# Compiles everything of the program that is in git, without a ROM:   packaging/compile_check.sh [compiler] [more flags]
#
# The readable C (c/), the machine under it (pc/src) and LakeSnes, each file to an object in build/ci; nothing is linked,
# because the program also needs the game's code, which is made from the player's ROM (packaging/build.sh).
# It finds what one compiler or system refuses and another takes. The window's files are left out, and named, if SDL2's
# headers are missing ($SDL_CONFIG, default sdl2-config). Used by .github/workflows/compile.yml.
cd "$(dirname "$0")/.."
CC=${1:-cc}
[ $# -gt 0 ] && shift
PY=${PYTHON:-python3}
command -v "$PY" >/dev/null 2>&1 || PY=python
B=build/ci
"$PY" tools/stage.py $B >/dev/null || exit 1
mkdir -p $B/obj
INC="-I$B/s/pc/src -I$B/s/c -Ipc/3rd/lakesnes"
FLAGS="-O1 -Wall -Wno-unused -fno-strict-aliasing -fwrapv"
case "$(uname -s 2>/dev/null)" in
Darwin) FLAGS="$FLAGS -D_XOPEN_SOURCE=600 -D_DARWIN_C_SOURCE" ;;
esac
SDL_CONFIG=${SDL_CONFIG:-sdl2-config}
SDL=
command -v "$SDL_CONFIG" >/dev/null 2>&1 && SDL=$("$SDL_CONFIG" --cflags)
good=0 bad=0 left=0
for f in $B/s/c/*.c $B/s/pc/src/*.c pc/3rd/lakesnes/*.c; do
    more=
    case "$f" in
    */sdl_*.c|*/ui_*.c|*/settings.c|*/rewind.c|*/window.c)
        if [ -z "$SDL" ]; then left=$((left + 1)); echo "left out (no SDL2 headers): $f"; continue; fi
        more="$SDL -Wextra -Wno-missing-field-initializers" ;;
    pc/3rd/*) more=-w ;;
    esac
    if $CC $FLAGS $more $INC "$@" -c -o $B/obj/$(basename "$f" .c).o "$f"; then good=$((good + 1)); else bad=$((bad + 1)); echo "FAILED: $f"; fi
done
echo "$CC: $good files compiled, $bad failed, $left left out"
[ $bad -eq 0 ]
