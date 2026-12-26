# Packages: what can be passed on, and how a player gets a program
State: 2026-12-25. **Nothing was uploaded or released.** Files: `packaging/`, `.github/workflows/compile.yml`, `licences/`.

## The rule
**None of the game's data may be in anything that is passed on**: no pictures, colours, maps, sound, songs, texts, tables. The repository holds none, and neither does a program: it takes them out of the
player's own ROM at the first start (docs/assets.md, "The asset files") and needs no ROM after that.
**A program does hold the game's code**, translated to C and compiled. The user has decided that such a program may be packaged (docs/DECISIONS.md 10, 2026-12-25). Whether and where one is uploaded is the user's
word each time.

## What a program holds that comes from the ROM
| part | made from | what it is |
|---|---|---|
| `build/pc/gen/game_00.c` to `game_23.c` (never in git) | the player's ROM or ours, by `tools/disasm.py` and `tools/recomp.py` | **the game's program**: each of its instructions as one C statement with its address and operand |
| `game_table.c` in the same place | the listing | `chunk_start`: the addresses of the 170 pieces the translation is cut into. No bytes of the ROM |
| `interp.c` | nothing of the game | an interpreter for addresses never decoded |
| `c/*.c` (in git) | written by this project | the same routines in readable C. Operands of the original's instructions stand in it as numbers, some of them in small arrays (15 places of colours in `c/ground_colours.c`, starts of scripts in `c/enemies2_bonus.c`) |
| `pc/src/assets_table.h` (in git) | cfg/assets.txt and the ROM, by `tools/asset_files.py` | where each asset file's bytes lie, their number, and 8 bytes of the SHA-1 of the 571 files with 32 bytes and more. No contents |
| `pc/3rd/lakesnes/apu.c` (in git) | LakeSnes | the 64 bytes of the console's own start program for the sound CPU (`bootRom`): not of this game, and not our work either |

**Tables that the recompiler copied: none.** Looked for in three ways (2026-12-25): the generated files hold no array but `chunk_start`; the packages have no 32 bytes in a row in common with the ROM; and of the 55 arrays of
4 and more numbers in `c/`, `pc/src/` and `pc/3rd/` none stands in the ROM, neither as bytes nor as words. The game reads its tables at run time, by address, from the asset files.

## The packages
    packaging/make_packages.py                # build/dist/dkc1-linux.tar.gz, dkc1-windows.zip; or: make packages

| | Linux | Windows |
|---|---|---|
| holds | `dkc1`, `README.txt`, `licences/` | `dkc1.exe`, `README.txt`, `licences/` |
| SDL2 2.32.10 | built from its source, linked statically (`packaging/linux/build_sdl2.sh`, into `build/sdl2-linux`) | its MinGW release, linked statically |
| needs | glibc 2.34 or later, nothing else (`packaging/linux/old_glibc.c` keeps newer names out) | Windows 10 (1903) or later; only DLLs of Windows |
| built with | gcc, `-s`, `-ffile-prefix-map` | MinGW-w64 in `build/mingw-root` (below) |

`packaging/README-players.txt` is the player's page. A block `[GAME_X ... ]` in it goes in only if `pc/src/game_port.h` has that feature, so the page does not promise what the program does not have.
What the script checks before a package stays in `build/dist` stands at its top; a package that fails one is deleted.

## The leak check
`packaging/leak_check.py <package>`: every file inside is looked at
- as it is, every 2nd and 4th byte, every 2nd word, with the bytes of each word changed over;
- with what is packed in it (zlib, gzip, zip, PNG; three deep) or written out in it (rows of numbers, hex digits, dumps, `\x` strings, base64);
- against the ROM (32 bytes in a row) and against what the readers make of it: 6.9 MB of unpacked blocks, tiles and sprites with one byte a dot, samples as sound of 16 bits, colours as RGB, BGR, RGBA, BGRA;
- for 1326 lines of the game's texts of 12 letters and more, whatever stands between the letters, also with 16 bits a letter;
- for pictures, sound, saved states and asset lists by their heads; for paths, names, addresses of this computer and its user; for files that are not on the list of what a package holds.

Its own test, `--plant`, puts one leak of each kind into a copy: **37 cases, 37 as they should be** (`leak_check --plant: PASS: 37 of 37 as they should be`). In that test a plant stands in 2 MiB of the program; the unchanged program is read whole.
**It does not find** (both are among the 37, as "not found"): fewer than 32 bytes in a row, and data that was changed in a way it does not know (4 KiB xored with $5A). **And it cannot see translated code**: it says in a NOTE that the program holds it.
**Allowed, with the reason:** runs that are blank, repeat a short pattern, or count in even steps, since every program has them. New on 2026-12-25: a blank stretch followed by such a count (`after_blank`, from DKC3). The Linux
program has 33 bytes in common with $E193D2: zeros and the words 1 to 8, in the program the beginning of a table that goes on to 16 and further. That exception covers 1543 of the ROM's 4194273 runs of 32 bytes, at 202 places,
the longest of them 52 bytes.

`packaging/audit.py` looks the same way at every file git would take, `pc/src/assets_table.h` included, and for short tables, licences and names of repositories. Planted: a copy of `assets_table.h` with 40 bytes of a table
or 48 bytes of a song in base64, a table of 16 bytes, one in nested braces, 64 bytes over several lines, a path, a picture, a `.dat` file: all named.
What it says about the tree as it is: `findings: EMAIL 1, NAME 7, ORIGIN 10, REPO 28`. NAME are phrases that also stand in the game's texts ("Cranky's cabin", "a single banana" in comments); ORIGIN are lines with the word "copyright"; EMAIL is in SDL2's licence.

## What must never be in git or in an archive
The ROM or a copy (`baserom/*.sfc`, a player's `dkc1.sfc`), a folder `assets/`, `build/` (listing, translated code, objects, programs, recordings, dumps), `src/bank*.s`,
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

## How the packages were tested (2026-12-25)
In a full copy of the tree (state of 22:25) that had nothing but the source and a ROM handed over:

| what | command | last line |
|---|---|---|
| the player's build, Linux | `packaging/build.sh <ROM>` | `build.sh: built build/pc/dkc1. Start: ...` |
| the player's build for Windows | `packaging/build.sh --windows` | `build.sh: built build/win/dkc1.exe and build/win/dkc1_headless.exe. Start: ...` |
| that exe on Windows 11 itself against the Linux program | `packaging/compare_builds.py build/pc/dkc1_headless build/win/dkc1_headless.exe` | `8 of 8 plays identical in both builds` |
| both packages, unpacked into a folder with a space and an accent, started with the ROM, then in another folder without it | `packaging/make_packages.py` | `packaged: 2 packages, played on: Linux, Windows itself` (614 files each, the same; memory 12E9CD0B on both) |
| packages spoiled on purpose | `packaging/make_packages.py --no-build --plant` leak, path, no-licence, old-program, library, new-glibc | `NOT PACKAGED: ...` six times out of six |

Not planned but seen: a source file was changed while the packages were being built; the check of freshness refused them.
**Not tested:** a real window, sound by ear, a controller, the file dialog, dropping the ROM on the window (the exe ran on Windows with SDL's dummy drivers); another Linux than this Ubuntu; an older Windows than 11; what
Windows' SmartScreen or a virus scanner says; macOS.

## How the player's build was tested before that (2026-12-25, a fresh `git clone` of the last commit in build/packages/, the ROM linked into baserom/)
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
| `packaging/packages.mk` | `build/disasm.json` when missing, `windows`, `compile-check`, `rom-check`, `packages`, `leak-check`, `leak-check-plants`, `audit` for the Makefile |
| `packaging/compare_builds.py` | two builds of the headless program over the same recordings, every fingerprint |
| `packaging/compile_check.sh` | every C file in git through one compiler, without a ROM |
| `packaging/make_packages.py`, `README-players.txt`, `linux/` | the packages for players |
| `packaging/leak_check.py`, `audit.py`, `public_names.txt` | what must not be in a package, in git; the name the user publishes under |
| `packaging/rom_check.py` | 32 bytes in a row of a file that are also in the ROM |
| `packaging/windows/` | SDL2's flags for MinGW; what Windows shows about the exe (manifest: UTF-8, sharp on dense screens) |

No CMakeLists.txt: the Makefile builds on every system named here, and a second build description would have to be kept equal to it.
