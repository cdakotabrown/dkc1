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
- The PC program is identical with Mesen2, all memory and beam position, in all 229 rooms and in levels played from start to goal.
- Open: small differences in the sound's echo and samples, three levels not played through by the tests, packages for
  Linux, Windows and macOS. The program has been tested by tools, not yet much by people.

## What you need
- Your own ROM: Donkey Kong Country, USA, Rev 2 (version 1.2). Its SHA-1 is in `baserom/game.sha1`.
- Linux, or Windows with WSL. `git`, `gcc`, `make`, `python3` with `venv`, `curl`; SDL2 (`libsdl2-dev`) for the window.

## Build
```
cp <your ROM> baserom/game.sfc
tools/setup.sh         # builds the assembler (cc65) and the emulator (Mesen2) inside the project
make                   # makes the disassembly from your ROM, assembles it, compares: "OK: build/game.sfc matches"
make pc window         # the PC program: build/pc/dkc1 (window), build/pc/dkc1_headless
build/pc/dkc1 baserom/game.sfc
```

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
| `licences/` | code by others that is used here |

## Licence
MIT, see [LICENSE](LICENSE). LakeSnes (sound CPU and DSP emulation, `pc/3rd/lakesnes`) is MIT as well, with its own licence file.
