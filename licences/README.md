# Code by others in this project
This project is MIT ([LICENSE](../LICENSE)). The game itself belongs to its makers; nothing of it is here.

## In the repository
| what | where | licence |
|---|---|---|
| Umihara Kawase project (same author, https://github.com/cdakotabrown/umihara-kawase): tools | tools/ (each file names it), src/*.inc, packaging/rom_check.py, packaging/make_packages.py, packaging/linux/, packaging/windows/dkc1.rc and dkc1.manifest, pc/src/assets*.c | MIT, umihara-kawase.txt |
| LakeSnes (SPC700 and S-DSP emulation) | pc/3rd/lakesnes | MIT, pc/3rd/lakesnes/LICENSE.txt |

pc/src, tools/recomp.py, packaging/windows/sdl_config.sh and the idea of packaging/compare_builds.py come from the sister project
Donkey Kong Country 2 and from snes-libble (same author, MIT as this project).
LakeSnes is changed here (pc/3rd/lakesnes/README.md lists what): the timers' first tick, a hook in every cycle, and since 2026-12-25
the sound chip in 32 steps a sample with a rate counter of 30720 states. That part is written here, on LakeSnes's arithmetic, from the
hardware's documented behaviour (which step of a sample reads, latches and writes what) and checked against what Mesen2 puts out
(tools/pclockstep.py --apu); no file of another emulator's sound chip or of another project was opened for it, and no code taken over.

## In a program that is built from it, and so in the packages
| what | how it gets in | licence |
|---|---|---|
| LakeSnes | compiled in | MIT, as above |
| SDL2 (window, sound, controllers) | Built by `packaging/build.sh` on Linux, macOS: the system's shared library, not part of the program. Linux package: SDL2 2.32.10 built from its source, linked statically (packaging/linux/build_sdl2.sh). Windows: SDL2 2.32.10's MinGW development archive, fetched from SDL's releases on GitHub into build/, linked statically | zlib licence, SDL2.txt |
| MinGW-w64 runtime, libgcc, winpthreads | Windows only: linked statically by the compiler | MinGW-w64: Zope Public License 2.1 and others, all permissive (its COPYING.MinGW-w64-runtime.txt); libgcc: GPL-3 with the GCC Runtime Library Exception, which allows this; winpthreads: MIT and BSD |
| the game's code, translated to C | made from the player's ROM by tools/recomp.py on the player's computer | not ours and not free; the user has decided that packages may hold it (docs/packages.md) |

The packages carry these texts in licences/ (packaging/make_packages.py refuses to make one without them): SDL2.txt, lakesnes.txt, umihara-kawase.txt, dkc1.txt (this project's own),
and for Windows MinGW-w64.txt.

## Only used while working, not part of any program
cc65 (zlib licence) and Mesen2 (GPL-3), both built from source into tools/ by tools/setup.sh, never linked or copied; MinGW-w64 as a compiler; Python.
