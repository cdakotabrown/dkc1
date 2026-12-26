# Donkey Kong Country (SNES, USA, Rev 2): disassembly, readable C, PC port

Source code that takes the 1994 Super Nintendo game apart and puts it together again:

- a **disassembly** that rebuilds the ROM byte for byte,
- the game's systems in **readable C**, compared with the original's code call by call while the game is played,
- a **native PC program** that behaves like the original, compared with an emulator after every frame,
- **documents** that explain how each part of the game works.

**No part of the game is in this repository**: no ROM, no graphics, sound, text or maps, and not the generated disassembly either.
You need your own ROM of the game; everything is made from it on your computer.

This is an independent project written from scratch. It is not affiliated with or endorsed by Nintendo or Rare.
Donkey Kong Country is a trademark of Nintendo.

## State
- The ROM is rebuilt byte for byte (`make`).
- All eleven areas of the game's code are in readable C (1464 routines); the sound CPU's program is in C beside the original.
- The PC program is identical with Mesen2, all memory and beam position, in all 229 rooms and in levels played from start to goal;
  the sound CPU's memory, the sound chip's registers and the echo buffer are identical in every video frame compared.
- Open: three levels are not played through by the tests, macOS is untested, and the program has been tested by tools,
  not yet much by people.

## What you need
- Your own ROM: Donkey Kong Country, USA, Rev 2 (version 1.2). Its SHA-1 is in `baserom/game.sha1`.
- To play: `git`, `python3`, a C compiler (`gcc` or `clang`), `make`, and SDL2 with its headers (`libsdl2-dev`) for the window.
- To rebuild the ROM and to run the checks as well: Linux, or Windows with WSL; `python3` with `venv`, `curl`.

## Build
The program, from a fresh clone and your ROM, in one command:
```
packaging/build.sh <your ROM>      # checks the ROM, translates its code to C, compiles: build/pc/dkc1
build/pc/dkc1 baserom/game.sfc     # the ROM once: the program takes the game's data into a folder assets beside it
```
| system | needs | state |
|---|---|---|
| Linux, WSL | `gcc` or `clang`, `make`, `python3`, `libsdl2-dev` | tested |
| Windows | on Linux or WSL: `packaging/build.sh --windows <your ROM>` with `gcc-mingw-w64-x86-64` makes `build/win/dkc1.exe` (SDL2 is fetched and linked in) | built and run on Windows 11 by the tests, without a display |
| Windows, MSYS2 | in the MINGW64 shell, with `git make python mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2`: `packaging/build.sh <your ROM>` | untested |
| macOS | Xcode's command line tools, `brew install sdl2`, then as on Linux | untested |

Neither the assembler nor the emulator is needed for that. They are for the rest:
```
cp <your ROM> baserom/game.sfc
tools/setup.sh         # builds the assembler (cc65) and the emulator (Mesen2) inside the project
make                   # makes the disassembly from your ROM, assembles it, compares: "OK: build/game.sfc matches"
make pc window         # the PC program: build/pc/dkc1 (window), build/pc/dkc1_headless
```

## Packages
`packaging/make_packages.py` makes `dkc1-linux.tar.gz` and `dkc1-windows.zip`: the program, a README for players, the licences. The game's pictures, sound, levels and texts
are not in them; the program takes them out of the player's own ROM at the first start and needs no ROM after that. The program does hold the game's code, translated for the PC.
What is checked before a package is made, and what the checks cannot see: [docs/packages.md](docs/packages.md).

## Tests
```
make test              # every check in a short form, about five minutes
make test-long         # the full amount, about three hours
```
What each line proves, and what none of them does: [docs/testing.md](docs/testing.md).
The checks that compare with the emulator need recordings that are made on your computer; without them those lines say SKIP.

## Where things are
| | |
|---|---|
| `c/` | the game in readable C, one group of files for each area |
| `pc/` | the machine under it: CPU glue, video, sound, window, saved states, rewind |
| `cfg/` | names of code and memory, entry points, tables, the map of code and data (addresses only) |
| `tools/` | disassembler, translator, the checks |
| `docs/` | how each part of the game works; [docs/PORT.md](docs/PORT.md) is the overview |
| `packaging/` | the player's build command, the Windows build, checks that nothing of the ROM is in a file |
| `licences/` | code by others that is used here |

## Licence
MIT, see [LICENSE](LICENSE). LakeSnes (sound CPU and DSP emulation, `pc/3rd/lakesnes`) is MIT as well, with its own licence file.
