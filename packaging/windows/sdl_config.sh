#!/bin/sh
# sdl2-config for the Windows build (packaging/build.sh --windows): SDL2's MinGW development archive, unpacked in
# build/sdl2-mingw or where SDL2_WIN points. Static, so the program needs no SDL2.dll beside it.
# After tools/win_sdl_config.sh of the sister project Donkey Kong Country 2 (same author, MIT).
S=${SDL2_WIN:-$(ls -d build/sdl2-mingw/SDL2-*/x86_64-w64-mingw32 | head -1)}
case "$1" in
--cflags) echo "-I$S/include -I$S/include/SDL2" ;;
--libs) echo "$S/lib/libSDL2.a -ldinput8 -ldxguid -ldxerr8 -luser32 -lgdi32 -lwinmm -limm32 -lole32 -loleaut32 -lshell32 -lsetupapi -lcomdlg32 -lversion -luuid -lcfgmgr32" ;;
esac
