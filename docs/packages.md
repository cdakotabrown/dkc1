# Packages: what can be passed on, and how a player gets a program
State: 2026-12-25. Nothing was uploaded or released. Files: `packaging/`, `.github/workflows/compile.yml`, `licences/`.

## The rule
**No part of the game may be in anything that is passed on.** The repository holds none (README.md). A built program does.

## What a built program holds that comes from the ROM
Looked at in a build from a fresh clone (`packaging/build.sh`, 2026-12-25):

| part | made from | what it is |
|---|---|---|
| `build/pc/gen/game_00.c` to `game_23.c`, `game_table.c`, `interp.c` (8 MB of C, never in git) | the player's ROM, by `tools/disasm.py` and `tools/recomp.py` | **the game's program**: each of its 51936 instructions (123553 bytes of the ROM, all of its code for the main CPU) as one C statement with its address and operand; `game_table.c` the list of where the pieces begin; `interp.c` holds no instruction of the game (an interpreter for addresses never decoded) |
| `build/disasm.json`, `build/game.cdl`, `src/bank*.s`, `src/labels.inc`, `src/ram.inc` (never in git) | the ROM | the listing the translation is made from; not compiled in |
| `c/*.c` (in git) | written by this project | the same routines in readable C: what the game does, in our words and names. No bytes, text, pictures, sound or tables of the game: tables are read from the ROM at run time by address. Of the 51936 instructions `tools/left.py` counts 2432 that are in no readable C yet |
| `pc/src`, `pc/3rd/lakesnes` (in git) | written by this project and LakeSnes | the console: nothing of the game |

No data of the game is compiled in: graphics, maps, sound, text and the sound CPU's program are read at run time from the player's ROM, of which the
window program keeps a copy in the player's folder (docs/frontend.md).
`packaging/rom_check.py` (32 bytes in a row that are also in the ROM) therefore finds next to nothing in the programs: 7 places in 4 of the 5 programs looked at (gcc window and headless, clang window, both exes), each 33 to 40
bytes of numbers that count (zeros and then the words 0 1 2 ... 8; 88 twelve times, then 89 8A ...; 0 1 1 ... 2 2 ...; addresses in steps of 4), as any
program's own tables have them and the ROM has them too. That says only that no table of the game was linked in.
**It cannot see translated code**, so it is no proof that a program may be passed on. Over all files git would take it says "no ROM data found".

## What can be passed on
- **(a) The source, built on the player's computer from the player's ROM.** That is the repository itself; `git archive` of it is the whole package.
  This is what exists and is tested (below).
- **(b) A program without anything of the game: not possible today.** Every program that plays contains the translated code. A program of the
  readable C and the console alone does not exist: 2432 instructions are in no C, the C is checked without the console's timing only (`--enhanced`),
  and the window program runs the translated code by default. Whether such a program, once it exists, may be passed on is the user's decision as well:
  the readable C is ours, yet it says step by step what the game's program does.
- **A program with the translated code** (what `packaging/build.sh` makes) **is not built for passing on**, on no system. It would be an archive of
  `dkc1` or `dkc1.exe`, a README and the licence texts of licences/README.md; the player would still need the ROM for all data. Nothing here makes
  such an archive. Left to the user.

## What must never be in git or in an archive
The ROM or a copy (`baserom/*.sfc`, the player's `dkc1.sfc`), `build/` (listing, translated code, objects, programs, recordings, dumps), `src/bank*.s`,
`src/labels.inc`, `src/ram.inc`, battery memory, saved states, pictures, sound. `.gitignore` keeps them out; `make rom-check` (packaging/packages.mk)
or `python3 packaging/rom_check.py baserom/game.sfc $(git ls-files)` looks at what git takes.

## The player's way: one command
    packaging/build.sh <your ROM>             # Linux, macOS, WSL, MSYS2 -> build/pc/dkc1, build/pc/dkc1_headless
    packaging/build.sh --windows <your ROM>   # Linux or WSL with MinGW-w64 -> build/win/dkc1.exe, dkc1_headless.exe

It checks the ROM (SHA-1 of `baserom/game.sha1`; a copier's 512 bytes are taken off; an archive, a wrong size or another version is refused with a
sentence), puts it to `baserom/game.sfc`, makes the listing and the translation and compiles.
**Needed:** `python3` (no package, no venv), a C compiler, `make`, SDL2 with headers for the window. **Not needed:** `tools/setup.sh`, cc65, Mesen2,
.NET: they serve the byte-for-byte rebuild of the ROM and the comparisons with the emulator. With `-include packaging/packages.mk` in the Makefile,
plain `make pc window` does the same from a fresh clone (it makes the listing if it is missing).

| system | needs | state |
|---|---|---|
| Linux, WSL | `gcc` or `clang`, `make`, `python3`, `libsdl2-dev` | tested, below |
| Windows, built on Linux or WSL | `gcc-mingw-w64-x86-64`, `curl`; SDL2's MinGW archive is fetched (sha256 checked) | built here, run on Windows 11 without a display, below |
| Windows, built in MSYS2 (MINGW64 shell) | `pacman -S git make python mingw-w64-x86_64-gcc mingw-w64-x86_64-SDL2` | **untested** |
| macOS | Xcode's command line tools (clang, make, python3), `brew install sdl2` | **untested**: no Mac here. build.sh adds `-D_XOPEN_SOURCE=600 -D_DARWIN_C_SOURCE` for `ucontext.h` (pc/src/apu_glue.c); makecontext is deprecated there and may need another coroutine. The workflow's macOS job will say whether it compiles |

MinGW-w64 without root on Debian or Ubuntu: `apt-get download gcc-mingw-w64-x86-64-posix gcc-mingw-w64-x86-64-posix-runtime gcc-mingw-w64-base
binutils-mingw-w64-x86-64 mingw-w64-x86-64-dev mingw-w64-common`, then `dpkg -x` each into `build/mingw-root`; build.sh finds it there.

## How it was tested (2026-12-25, a fresh `git clone` of the last commit in build/packages/, the ROM linked into baserom/)
| what | command | last line |
|---|---|---|
| Linux, one command, gcc 15.2 | `packaging/build.sh` | `build.sh: built build/pc/dkc1. Start: ...` (40 s with 4 jobs) |
| its program plays the recordings | `tools/replaycheck.py --every 1 --exe <clone>/build/pc/dkc1_headless world_1 cranky_1 gameover_1 playlevel22_1` | `4 of 4 recordings identical, 12857 fingerprints` |
| its window starts | `dkc1 baserom/game.sfc --folder <new>` with SDL's offscreen and dummy drivers, scripted: 360 pictures, then quit | `360 memory: 9FEA4B89, frame 359, sound on`; exit 0 |
| plain make, with the include line | `make pc window` in another fresh clone | both programs built; `make rom-check`: `no ROM data found` |
| clang 21 | `make pc window PCB=build/pc-clang PC_CC=clang`; `packaging/compare_builds.py <gcc> <clang>`; replaycheck as above | `8 of 8 plays identical in both builds`; `4 of 4 recordings identical, 12857 fingerprints` |
| Windows, MinGW-w64 gcc 13 | `packaging/build.sh --windows` (with the change to pc/src/native.c below; the last commit did not have it) | `build.sh: built build/win/dkc1.exe and build/win/dkc1_headless.exe` |
| the exe on Windows itself (started from WSL; Windows 11, 10.0.26300) | `packaging/compare_builds.py <clone>/build/pc/dkc1_headless <clone>/build/win/dkc1_headless.exe` | `8 of 8 plays identical in both builds` (four recordings, translated code and readable C, every logic frame) |
| dkc1.exe on Windows, offscreen | as the Linux window, the ROM by its Windows path | `360 memory: 9FEA4B89, frame 359, sound on`: the same memory as on Linux; exit 0 |
| what the exe needs | `objdump -p` | only DLLs of Windows (kernel32, msvcrt, user32, gdi32, winmm, ole32 ...): no SDL2.dll, no libwinpthread |
| no ROM: every C file in git | `packaging/compile_check.sh gcc`, `clang`, MinGW | `106 files compiled, 0 failed, 0 left out` (gcc, clang); MinGW: `105 files compiled, 1 failed` (native.c, repaired since) |
| **the working tree of 2026-12-25, 13:02**, Windows build | a copy of the tree in build/, `packaging/build.sh --windows` | `build.sh: built build/win/dkc1.exe and build/win/dkc1_headless.exe` (3 min with 2 jobs) |
| its headless exe on Windows itself against the Linux build of the same sources | `packaging/compare_builds.py <linux> <exe>` | `8 of 8 plays identical in both builds` |
| no ROM, MinGW, the same tree | `packaging/compile_check.sh` as the workflow calls it | `106 files compiled, 0 failed, 0 left out` |

**Not tested:** macOS; MSYS2; Wine; a real display, sound by ear, a controller, the file dialog on Windows; another Linux than this Ubuntu 26.04; a
compiler older than gcc 13; `dkc1.exe` (the window) of the working tree: it was built and not started, the row above is of the last commit. The workflow has never run on GitHub.

## Fault found and repaired: pc/src/native.c did not compile for Windows
`sigjmp_buf`, `sigsetjmp`, `siglongjmp`, `setitimer` and `SIGVTALRM` do not exist in MinGW. They serve the check (`NATIVE=check`): its time limit and its way out of a memory fault.
Since 2026-12-25 `pc/src/native.c` defines them on `_WIN32` as `jmp_buf`, `setjmp`, `longjmp`, `SIGTERM` and an empty `time_limit`. The exe gives the same fingerprints as Linux;
`NATIVE=check` was not tried on Windows and has no time limit there.

## The workflow (.github/workflows/compile.yml)
Without a ROM nothing can be translated, linked or played on GitHub. What runs: `packaging/compile_check.sh` puts every C file of git through gcc,
clang and MinGW-w64 on Ubuntu and through clang on macOS, and `python3 -m compileall` reads the tools. It would have shown the fault above, and it
is the only look at macOS there is. With the native.c of before 2026-12-25 its MinGW step failed; here it passes now.

## Tools
| file | does |
|---|---|
| `packaging/build.sh`, `take_rom.py` | the player's command; the check of the ROM |
| `packaging/packages.mk` | `build/disasm.json` when missing, `windows`, `compile-check`, `rom-check` for the Makefile |
| `packaging/compare_builds.py` | two builds of the headless program over the same recordings, every fingerprint |
| `packaging/compile_check.sh` | every C file in git through one compiler, without a ROM |
| `packaging/rom_check.py` | 32 bytes in a row of a file that are also in the ROM |
| `packaging/windows/` | SDL2's flags for MinGW; what Windows shows about the exe (manifest: UTF-8, sharp on dense screens) |

No CMakeLists.txt: the Makefile builds on every system named here, and a second build description would have to be kept equal to it.
