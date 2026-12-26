# The tests: `make test`, `make test-long`

`tools/test.py` runs every check of the project, each as a command of its own, and prints one line for each result. It adds nothing to what the checks compare: they belong to their
areas, and their documents say how each one works. This page says what a line proves, what the short form leaves out, and what no line proves.

    make test                 the short form
    make test-long            the long form: hours
    tools/test.py [--long] [--only name,...] [--jobs 2] [--list]

## A line

    <name>  PASS|FAIL|SKIP  <the check's own last line, as it printed it>  [<seconds> s, computing <seconds>]

"computing" is the processor time of the check and of all it started: where it is near the seconds, the check was not held up by others.

- **PASS**: the command ended with 0 *and* its last line has the form and the numbers asked for ("4 of 4 recordings identical", "229 levels", more than 0 fingerprints). A run that
  compared nothing shows no differences either: that is a FAIL here.
- **FAIL**: anything else. `time (limit n s)` in front means the limit was hit and the whole process group was ended. On a busy computer that says nothing about the game; it is
  still not a pass: run that line again with `--only`.
- **SKIP**: not run, with the reason on the line: no ROM, no listing, no emulator, no emulator place free after the wait (30 s, long form 600 s), a recording that is not in
  `build/lockstep`. A SKIP is not a pass: the last line counts it under "not passed", and the exit code is 1.
- `tools/ccheck.py` is judged by its last line, not by its exit code: it ends with 1 also for NODATA, a routine that the chosen runs never called or that cannot be compared alone
  (it waits or never returns). With one run for an area that number cannot be 0. PASS here: 0 FAIL, 0 broken runs, at least one routine compared by real calls. The line shows how
  many were FORCED (compared only by invented calls) and NODATA (not compared): **they are not covered by that line.**
- The last line: `test: n checks: a PASS, b FAIL, c SKIP; not passed: b + c; seconds (computing, the longest check); load before, after`. Exit code 1 unless every line is PASS.
- Everything a check printed: `build/tests/log/<name>.out` and `.err`. The lines of the last run: `build/tests/last.txt`.

## How it runs
- The program is built first (line `build`), in `build/tests`, from what the areas have **published** (`build/good`; `make pc window PCB=build/tests AREA=kernel`): a file that
  somebody is writing in `c/` or `pc/` has no part in it. The line names the newest published file. If something is published while the checks run, a `note:` before the last line
  names the files: that run tested the state before.
- The checks themselves and what they read besides the program are the tree's: `tools/`, `cfg/`, `src/`; `tools/results.py` reads the NATIVE lines of `c/`, `tools/spccheck.py`
  compiles `c/spc_*.c`.
- Each check is told to run one process (`--jobs 1`); `--jobs` of test.py (default 2) is how many checks run at once. Each has a time limit that ends its whole process group, and
  the group is ended when the check is over, too. Nothing opens a window or makes a sound (`SDL_VIDEODRIVER=offscreen`, `SDL_AUDIODRIVER=dummy`).
- Checks that write the same files never run together (the sound driver's test build, the readers' account, the window's folder), and a recording in `build/lockstep` that
  `tools/pclockstep.py` is writing again is not read by another check meanwhile.
- Mesen2 runs only where the log or the pictures of a scenario are not kept (`build/lockstep`, `build/video_ref`; the key holds the scenario and the probe's text), and for
  `assets-packed`. So after a change to the probes the next run is slower by the emulator's time.
- `tools/spccheck.py --build FOLDER` builds in a folder of its own, so runs by hand can go side by side; the lines `spc` and `spc-faults` use the default folder and stay locked.
- `--program FOLDER` takes a program that is there (a copy with a planted fault, `tools/variant.py`), `--src FOLDER` another listing for `rom`, `--readers FOLDER` other readers for the `assets-` lines.

## The checks

| line | command | what is compared | proves | does not prove |
|---|---|---|---|---|
| `make` | `make` | SHA-1 of the ROM that `make` builds with `baserom/game.sha1` | the listing as built is the cartridge | see `rom` |
| `rom` | every `src/bank*.s` assembled anew into `build/tests/rom`, linked, all 4194304 bytes with `baserom/game.sfc`, SHA-1 of both | every byte is accounted for, without trusting an older object file | that anything is understood: data is taken from the ROM by `.incbin` |
| `entries-check`, `entries-verify` | `tools/find_entries.py --check`, `--verify` | the list of entries reached through tables, scripts and pointers is what the ROM gives; no code runs into data, every table has a reason for its end | the listing's split into code and data | code that nothing leads to (docs/dispatch.md) |
| `spcdis` | `tools/spcdis.py --check` | the listing of the sound CPU's program: code and data do not overlap, no byte left over | the same for the 3491 bytes of the sound program | |
| `results` | `tools/results.py` | for each routine in C: the registers and flags its callers read are named in its NATIVE line (so they are compared) | a forgotten result cannot hide | routines whose callers are not known (656, called through pointers): the line counts them |
| `c-<area>` | `tools/ccheck.py <area>` | each routine in readable C against the original's code, call by call while the game is played: all of memory but the stack below the entry, hardware writes in order, the named registers, DB, D, S; with real calls and with invented values | the routine does what the original does in the situations of these runs | routines FORCED or NODATA in the line; branches that the runs did not take; states that the runs never had |
| `play` | `tools/playcheck.py` | a whole play with the C in place against the same play by the translated code: fingerprint of all of WRAM, VRAM, CGRAM, OAM and SRAM every 10th logic frame (not `$2C/$2D` and the stack page, see the tool) | the routines in C work together | random pads: they hardly get anywhere |
| `replay` | `tools/replaycheck.py` | the same for recordings (menus, map, shops, bosses, ending, levels played to their goal), **every** logic frame (`--every 1`) | the C in screens that random pads do not reach | what the recordings do not do |
| `lockstep`, `lockstep-*` | `tools/pclockstep.py` | the program (translated code, parity mode) against the original in Mesen2: all of low WRAM and the beam position after every logic frame, the rest of WRAM, VRAM, CGRAM, OAM, SRAM every 30; nothing left out; a scenario must reach its last step | the program is the game, to the clock, where the scenarios go | what they do not reach; Mesen2's own faults; the readable C (that is `play`, `replay`, `c-`) |
| `sound`, `sound-screens`, `sound-rooms`, `sound-play` | `tools/pclockstep.py --apu 1` | as `lockstep`, and in every video frame, when line 225 begins and at line 0 behind it: the sound CPU's 64 KiB of memory without its ports, all 128 registers of the sound chip (ENVX and OUTX, too), and apart from them the echo buffer, which the chip writes by itself; a difference is a FAIL, and so is a run without a sample | the sound CPU's program runs to the cycle as in Mesen2, and the chip (LakeSnes, changed: docs/sound.md) makes the same voices, envelopes and echo | the two numbers a sample that leave the chip for the loudspeaker (main volume, echo volume, mute): nothing here reads them from Mesen2; how it sounds |
| `sound-volumes` | `tools/pclockstep.py --apu 1 --volumes 50,0` | as `sound`, while the program plays the music at half and the effects at none: the two volumes change nothing that the game or the sound CPU can read (found: 2 added to a sample of the echo buffer while the volumes are not 100) | what is heard: `volumes` in `tools/check_window.py` |
| `sound-song1a` | `tools/spcmem.py` | while a recording of level 1 played to its goal is on the map with song $1A: the song's block, the effects and every sample in the sound memory against the ROM | the tune of a level finished for the first time is loaded as the readers say | that it is what Mesen2 has: that is `sound-play` |
| `spc`, `spc-faults` | `tools/spccheck.py`, `--faults` | the sound CPU's driver in C against the original's code on the SPC700 of LakeSnes, after each round of its loop: songs, effects, changes, invented songs; 18 planted faults | the driver in C | the program does not use it: it runs the original's sound code on LakeSnes |
| `assets-levels`, `-transfers`, `-texts`, `-catalogue`, `-packed`, `-sound`, `-faults` | `tools/check_assets.py ...` | the readers `tools/data_*.py` against the program's memory at two moments of each of the 229 rooms; every DMA transfer from ROM in 321 plays is one a reader names; texts read whole; `cfg/assets.txt` has every byte once; the unpacker against the original in Mesen2; the sound memory while songs play; 19 planted faults | the formats as the readers have them | most of these lines read kept dumps and logs: they prove the readers, not the program of today ("Which `assets-` lines run the program") |
| `start` | `tools/check_start.py --short` (long: without it) | the asset files: the program's table is what cfg/assets.txt gives and holds no contents; the folder gives the ROM back; recordings and a played level with the ROM covered up; each file spoiled; wrong ROMs | the first start's result, without a window | the steps of the install and its interruption: `window` (`first_start`, `killed`, `disk_full`) |
| `leaks` | `packaging/leak_check.py --plant <package>` | 37 cases: a package as it is, and with one leak of each kind | the check that packages go through notices what it says it does (docs/packages.md) | what it says it does not: runs under 32 bytes, data changed in unknown ways, translated code |
| `window` | `tools/check_window.py` (short: `--short`) | the window program by script, without a window: first start, settings, battery, states (complete, damaged, in recordings), widths, the picture in the window, rewind, the sound sent to the device, the same machine as the headless program; short form then `tools/check_video.py --scenes title,room:1` | saved states and rewind forget nothing; the front end hands on picture and sound unchanged | how it looks, sounds and feels; an even pace (the tests that measure time are in the long form only and need a quiet computer) |
| `window-c` | `tools/check_window.py --native` | states and rewind with the readable C in place | | |
| `video-screens`, `video-kinds` | `tools/check_video.py` | every pixel of the program's pictures (256 or 512 x 224) against Mesen2's at the same logic frames | the renderer, where the scenes go | pictures between the chosen frames; a display |

**Which `assets-` lines run the program.** `tools/test.py` hands its program on (`tools/check_assets.py --exe`, default `build/play/dkc1_headless`) where the check runs one:

| line | reads | runs |
|---|---|---|
| `assets-catalogue` | `cfg/assets.txt`, `build/disasm.json`, the log of the plays (`build/assets/romwatch*`) | `tools/find_assets.py` once more, into a file under `build/`; no program. The check changes nothing: after a `make disasm` it is FAIL until `tools/find_assets.py` has been run |
| `assets-transfers`, `assets-texts` | the log of the plays | nothing |
| `assets-levels` | the kept dumps `build/assets/dumps` | the program only for a dump that is not there. With all dumps there it passes with `--exe /bin/false`, too: it says nothing about the program. A dump that is made is kept: do not run it with a spoiled `--program` while dumps are missing. To make all of them with today's program, move the folder away first |
| `assets-packed` | the ROM | Mesen2, no program |
| `assets-sound` | the recordings of `build/lockstep` | **the program**, every time |
| `assets-faults` | as the line of each fault | the program for the fault in `data_sound.py`, Mesen2's kept answers for the unpacker |

Not in the tests: `tools/cover.py` (it is no comparison: it adds what ran to the code map `build/game.cdl`, which is the lead's to change), `tools/ccov.py` (lists the lines of C that
no comparison ran: a report, not a verdict), `tools/data_watch.py` (makes the logs behind `assets-transfers` and `assets-texts` anew: hours), the three tests of `check_window.py`
that measure time in the short form (`pace`, `sound`, `frame_time`: they need a quiet computer; the long form runs them, and there a FAIL of these three under load proves nothing).

## What the short form leaves out
In a run, the short form compares the same memory, as often, as the long one. It makes fewer runs:

| line | short | long |
|---|---|---|
| `make`, `rom`, `entries-*`, `spcdis`, `results`, `assets-levels` (229 rooms), `-transfers`, `-texts`, `-catalogue` | the same | the same |
| `c-<area>` | one run for each area: a level in which its code runs (kernel 22, loader 8, levelrun 57, player 12, ground 7, objects 46, things 7, enemies1 22, enemies2 104) or a recording (screens: `world`, frames: `start`); 0.3 of the usual work for invented calls (`--seconds 0.3`); `--sweep` | the attract mode and the 12 levels of "spread" with seeds 1 and 2 (25 runs), and as `c-<area>-rec` 17 recordings: 12 screens and the levels 1, 10, 22 and the bosses 224, 227 played to their goal; the usual work for invented calls; `--sweep`; 900 s of computing a run |
| `play` | the attract mode and level 22, seed 1 | attract and 12 levels, seeds 1 and 2: 25 plays |
| `replay` | 4 recordings: `world`, `cranky`, `gameover`, level 22 played to its goal | every recording in `build/lockstep` that is not `room`, `level` or `random` (80 on 2026-12-25) |
| `lockstep` | 5 runs: `candy`, `bonus`, rooms 1 and 104, level 1 played to its goal | 22 scenarios of screens; every finished recording of `build/play` (levels played from start to goal); all 229 rooms in six pieces |
| `sound` | rooms 22 and 1, about ten seconds of each: 2462 and 2353 video frames (room 1 has noise, room 22 none); `sound-song1a` | `sound-screens`: logos, title and attract mode, the start, the map, Cranky's house, the water level, two bosses beaten, the ending; `sound-rooms`: one room for each of the 17 songs a level's routine names; `sound-play`: level 1 from its start to the goal and the map; `sound-song1a` |
| `spc` | `--quick`: effects on 2 of 8 voices, 600 instead of 8000 ticks of mixed songs, 15 instead of 150 invented songs, the song list as it is | everything, and the 18 planted faults (`spc-faults`) |
| `window` | 20 of the 66 tests with smaller amounts (one recording instead of eight, two moments instead of four), then the pictures of the title and of room 1 | all 66 tests, then `window-c` |
| pictures | title and room 1 (inside `window`) | 19 scenes of screens every 40th logic frame, one room of each of the 29 sceneries, all 229 rooms in six pieces (`video-rooms1` to `6`) |
| `assets-packed`, `-sound`, `-faults` | not run | run |

Both forms run `tools/ccheck.py` with `--sweep` (the Kongs are slid pixel by pixel past each object) since 2026-12-25 03:45. Without it two faults planted by the lead passed
every line of both forms: a wrong limit on a calculated distance or speed (`speed - 0x0301` in `c/things_platform.c`, `time >= 0x81` in `c/objects_anim.c`). With it, in the
short form: `c-things` FAIL `20 PASS, 90 FORCED, 0 WEAK, 4 FAIL, 5 NODATA of 119 routines` and `c-objects` FAIL `33 PASS, 278 FORCED, 1 WEAK, 1 FAIL, 39 NODATA of 352 routines`
(`build/scratch/tests/sweep.txt`). The eleven short `c-` lines then compute 220 s instead of about 165 s; the short form stays between five and six minutes.

**What the short form still lets through:**
- a fault in a routine that its one run never calls: in the short lines 0 to 41 routines of an area are NODATA and most are FORCED, that is compared by invented calls alone
  (objects: 35 PASS, 275 FORCED, 41 NODATA of 352). A wrong limit in an object type that level does not hold is not met, sweep or no sweep;
- a fault that needs another seed or more invented calls: `c-enemies1` failed with `--seconds 0.3` and not with 1, the loader's `upload_further_samples` the other way round
  ("Results");
- a fault in a screen, shop, boss or ending whose recording is not among the four of `replay` and the two of `c-screens` and `c-frames`;
- a fault of the program against Mesen2 in any room but 1 and 104 and any screen but Candy's and a bonus room;
- pictures other than those of the title and room 1; time (pace, sound without gaps, time of a frame); the unpacker against Mesen2; the sound memory of the songs against the ROM (`assets-sound`; song $1A is in the short form);
- a fault of the sound CPU or the chip that shows in no song but the one of room 22 and the tune of a finished level.
The long form runs all of these; what even it does not reach is in "What no line proves".

## Can the lines fail?
Each line was run once against a copy with one small fault, 2026-12-24 23:21 to 23:29 (`build/scratch/tests/faults.sh`, output `faults.txt`; programs with a changed line by
`build/scratch/tests/variant.py`, which never touches `c/` or `pc/`). All short-form commands:

| planted | in | line | result as printed |
|---|---|---|---|
| `erase_slot(SlotOfGame + 2)` for `+ 1` | `c/ground_save.c` | `c-ground` | FAIL `ground: 29 PASS, 65 FORCED, 1 WEAK, 1 FAIL, 20 NODATA of 116 routines` |
| `(pad \| PadHeld1)` for `(pad ^ PadHeld1)` in the pads pressed | `c/kernel.c` | `c-kernel` | FAIL `kernel: 9 PASS, 0 FORCED, 0 WEAK, 2 FAIL, 0 NODATA of 11 routines` |
| the same | | `play` | FAIL `exit 1: 1 of 2 plays identical, 900 fingerprints, 71874 calls of C` |
| the same | | `replay` | FAIL `exit 1: 0 of 4 recordings identical, 0 fingerprints` |
| the product of `$4203` plus 1 | `pc/src/bus.c` | `lockstep` | FAIL `exit 1: 3 of 5 runs identical` (rooms 1, 104 and level 1; `candy` and `bonus` never multiply and stay identical) |
| `lda #$03` for `#$01` at $80800F | a copy of `src/bank00.s` | `rom` | FAIL `exit 1: rom: 4194303 of 4194304 bytes equal ... SHA-1 NOT as baserom/game.sha1; first difference at file offset $008010` |
| `y * 32` for `y * 64` in a map's index | a copy of `tools/data_maps.py` | `assets-levels` | FAIL `exit 1: 229 levels, 36 problems` |
| a tile's palette `& 3` for `& 7` | `pc/src/video_beam.c`, headless program only | `window` | FAIL `exit 1: check_window: 1 FAILED; 46 pictures equal, 186 different` |
| the chip's rate counter with 30721 states for 30720 (as LakeSnes had it) | a copy of `pc/3rd/lakesnes/dsp.c` (`build/sound2/f1`) | `sound` | FAIL `exit 1: 0 of 1 runs identical` (`the sound CPU differs`: of 82 samples every 30 frames registers 53, echo buffer 54 equal) |
| the sound CPU caught up to the end of the CPU's cycle for the start of line 225 | a copy of `pc/src/apu_glue.c` (`f3`) | `sound` | FAIL `exit 1: 0 of 1 runs identical`; with a look only every 30 frames this one passed: the line looks in every frame |
| one byte of song $1A changed when it is written to the sound memory | a copy of `pc/3rd/lakesnes/apu.c` (`f4`) | `sound-song1a` | FAIL `exit 1: song $1A: in none of 94 looks into the sound memory of level1 did its block lie at its address while the chip ran` (and `sound` FAIL) |

Eight lines of six kinds, none missed; the three rows of `sound` came on 2026-12-25 (`tools/test.py --program build/sound2/pf1 --only sound`). Not planted here: `spc` (its own `--faults` is the line `spc-faults` of the long form), `entries-*`, `spcdis`, `results`, `assets-transfers`,
`-texts`, `-catalogue` (docs/dispatch.md and docs/assets.md have their owners' planted faults), `make`.
The runner itself: a check that runs into its limit gives `FAIL  time (limit n s)` and its whole process group is gone afterwards; a missing recording gives SKIP with the file's
name; both tried, see "Results".

## Tools for a closer look
Not lines of the tests; each explains itself at its top. The default program is `build/tests/dkc1_headless`, what `make test` builds from the published files.

| tool | for |
|---|---|
| `tools/variant.py` | a copy of the program with a planted fault (or with a part of the check taken out), in `build/variant/<name>` |
| `tools/reccheck.py`, `tools/mk_recs.py`, `tools/drive.py` | `replay` for recordings that hold only buttons (`build/recs`, `build/play`); makes those of the screens' rare branches |
| `tools/chain.py` | Mesen2 = translated code = readable C, over the kept logs of Mesen2, every logic frame |
| `tools/state.py` | what was invented in a call that differs in `tools/ccheck.py` |
| `tools/notrun.py` | the instructions of any range that no compared call has run |
| `tools/mapkind.py` | reads from the ROM which levels have a map in rows: the reason of an ASSUME in `c/ground_map.c` |

With the kernel's fault of the table above (`variant.py`, 2026-12-25): `ccheck.py kernel` 2 FAIL, `chain.py` "all links hold in 0, not in 1", `reccheck.py --every 1 choice` FAIL. The recording `start2` does not find it: the game does not read the pads again there while the button is still held.

## Results
All on 2026-12-24, one computer with 24 cores shared with other work, `--jobs 2`. Outputs: `build/scratch/tests/`.

### Short form
| run | begun | load before, after | time | result |
|---|---|---|---|---|
| 0 (Mesen2 ran for three scenarios whose kept logs no longer fitted) | 23:10 | 26.69, 18.22 | 388 s | 26 PASS, 1 FAIL |
| 1 | 23:30 | 22.12, 23.86 | 339 s | 26 PASS, 1 FAIL |
| 2 | 23:36 | 23.86, 27.63 | 338 s | 26 PASS, 1 FAIL |
| 3 | 23:42 | 27.34, 25.20 | 362 s | 26 PASS, 1 FAIL |
| 4, with computing time | 23:50 | 23.44, 23.85 | 314 s, computing 596 s | 26 PASS, 1 FAIL |

Run 4 shows what the time is made of: `window` took 313 s and computed 315 s, the other 26 lines together 281 s, and each line computed nearly as long as it took. So the load of
23 to 27 on 24 cores hardly slowed anything, and on a quiet computer the short form takes about the same: **a little over five minutes, and `window` alone decides it**
(`tools/check_window.py --short` is one process for five minutes; everything else fits beside it). With `--jobs 1` it would be about ten minutes.

The FAIL of all five runs is `c-enemies1`: `type_58` ($B6AC21), level 22 seed 1, 17 differences in invented calls (`$0D15`: original $85, C $84). It is the same with the program
built at 22:59, so it does not come from a publish during the runs. With the usual amount of invented calls (`--seconds 1`) the same level does not meet it; the other way round,
`tools/ccheck.py loader --levels 8` with `--seconds 1` gives 1 FAIL (`upload_further_samples`, $8AB43C: "the C reads the sound ports more often than the original") that the short
form's `--seconds 0.3` does not meet. Both are for their areas to judge (a fault of the C, or a state the game cannot be in).

After the runtime published at 23:56:08 (registers at the `wai` of a frame routine are compared), `c-frames` is FAIL as well: `frames: 3 PASS, 0 FORCED, 0 WEAK, 14 FAIL, 30 NODATA
of 47 routines` (23:59); the area `frames` is at work on it.

The runner: with `MESEN_SLOTS=0` the line `lockstep` is `SKIP  no emulator place free (waited 30 s)` and the exit code 1; a check whose recording is missing is SKIP with the file's
name; `--limit 20 --only spc` gives `FAIL  time (limit 20 s)` and no process of the check is left.

### Long form
One whole run, `tools/test.py --long`, 2026-12-24 23:58 to 2026-12-25 02:34, on the state published until 23:56:08 (`build/scratch/tests/long.txt`):

    test-long: 58 checks: 49 PASS, 9 FAIL, 0 SKIP; not passed: 9; 9363 s (computing 19020, the longest check 2461); load 21.44 before, 12.87 after

2 hours 36 minutes with two checks at a time; every check computed nearly all of its time. The kept logs and pictures of Mesen2 were there for most scenarios; where the emulator
has to run again the long form takes longer by that.

| lines | result as printed |
|---|---|
| `make`, `rom`, `entries-check`, `entries-verify`, `spcdis`, `results`, `assets-catalogue`, `-transfers`, `-texts`, `-levels` | PASS, as in the short form |
| `spc` | PASS `all equal` (115 s); `spc-faults`: PASS `18 of 18 planted faults found` (172 s) |
| `assets-packed` | PASS `13 packed blocks in the ROM, 13 unpacked by the original in Mesen2, 0 differ or were not seen` (152 s) |
| `assets-sound` | PASS `sound memory: 1177215 bytes of songs, effects and samples compared in 26 songs, 0 differ` (580 s); `assets-faults`: PASS `19 of 19 planted faults found` |
| `window` | **FAIL** `check_window: 1 FAILED` (1040 s): `state_globals`: `bus.c: stack_dead_pc, stack_dead_read, stack_watch, stack_written` are neither in the saved state nor listed as not needed there; they came with the runtime published at 23:56:08. The other 37 tests passed, `pace`, `sound` and `frame_time` among them (load about 20) |
| `window-c` | PASS `check_window: all passed` (268 s) |
| `video-screens`, `video-kinds`, `video-rooms1` to `6` | PASS: 1790, 2813 and 3880 + 3880 + 3880 + 3880 + 3880 + 2813 pictures equal, 0 different |
| `play` | PASS `25 of 25 plays identical, 10500 fingerprints, 877645 calls of C` (184 s) |
| `replay` | PASS `80 of 80 recordings identical, 348154 fingerprints` (every frame; 502 s) |
| `lockstep-screens` | PASS `22 of 22 runs identical` (500 s) |
| `lockstep-plays` | PASS `31 of 31 runs identical` (1256 s): 31 levels and bosses played from start to goal by recorded buttons |
| `lockstep-rooms1` to `6` | PASS: 40, 40, 40, 40, 40 and 29 of as many runs identical (all 229 rooms; 227 to 309 s a piece) |
| `c-kernel`, `c-screens`, `c-loader`, `c-player`, `c-things`, `c-enemies2`, each with `-rec`; `c-ground`, `c-objects-rec` | PASS, 0 FAIL, 0 broken runs (59 to 1270 s) |
| `c-levelrun` | **FAIL** `0 PASS, 104 FORCED, 0 WEAK, 0 FAIL, 42 NODATA of 146 routines; 25 runs, 24 broken`: 24 runs ran into `tools/ccheck.py`'s own limit of 100 s of computing. The long form gives `--timeout 900` since; the line was run again, below |
| `c-levelrun-rec` | **FAIL** `38 PASS, 96 FORCED, 2 WEAK, 3 FAIL, 7 NODATA of 146 routines; 17 runs, 2 broken`: `load_chosen_level` ($8082AF) with **real** calls (a write to `$2100`: original $00, C $80, and the original writes twice more), `logic_cave` and `logic_boss` with invented values; the recording `ending` ran into the 100 s |
| `c-ground-rec` | **FAIL** `75 PASS, 37 FORCED, 2 WEAK, 1 FAIL, 1 NODATA of 116 routines`: `restart_game` ($B8974B) has one call and the original does not come back from it, which the tool counts as FAIL |
| `c-objects` | **FAIL** `88 PASS, 242 FORCED, 1 WEAK, 2 FAIL, 19 NODATA of 352 routines`: `step_simple_animation` ($BE8414, level 48) and `make_quiet_without_tiles` ($B5801C, level 110), invented values |
| `c-enemies1`, `c-enemies1-rec` | **FAIL** `2 FAIL` and `1 FAIL`: `type_58` ($B6AC21), `type_69` ($B6A892), `type_45` ($B6836E), invented values |
| `c-frames`, `c-frames-rec` | **FAIL** `21 FAIL` and `29 FAIL` of 47 routines: the registers at the `wai` of a frame routine, compared since 23:56:08; the area `frames` published its repair while this ran |

The outputs of the failed lines are kept as `build/scratch/tests/c-*_02*.out`.

Run again on what was published until 01:55:55 (`build/scratch/tests/again.txt`, begun 02:36):

| lines | result as printed |
|---|---|
| the short form, whole | `test: 27 checks: 25 PASS, 2 FAIL, 0 SKIP; not passed: 2; 285 s (computing 642, the longest check 274); load 11.35 before, 13.48 after`. FAIL: `window` (`check_window: 1 FAILED; 232 pictures equal, 0 different`: `state_globals`, as above) and `c-frames` (`16 PASS, 0 FORCED, 0 WEAK, 1 FAIL, 30 NODATA of 47 routines`: `player_choice_frame` $80E047, the V flag, invented values, recording `start`). `c-enemies1` is PASS there: with the new runtime the invented calls are other ones |
| `c-screens`, `c-screens-rec`, `c-objects-rec`, `c-frames-rec` | PASS (`frames: 39 PASS, 2 FORCED, 0 WEAK, 0 FAIL, 6 NODATA of 47 routines; 17 runs, 0 broken`) |
| `c-frames` | FAIL `29 PASS, 3 FORCED, 0 WEAK, 1 FAIL, 14 NODATA of 47 routines; 25 runs, 0 broken` |
| `c-levelrun` with `--timeout 900` | FAIL `50 PASS, 84 FORCED, 3 WEAK, 2 FAIL, 7 NODATA of 146 routines; 25 runs, 0 broken` (2968 s): `load_chosen_level` ($8082AF) with real calls, level 78; `logic_forest` ($8099C5), invented values, level 150 |
| `c-levelrun-rec` | FAIL `45 PASS, 89 FORCED, 2 WEAK, 3 FAIL, 7 NODATA of 146 routines; 17 runs, 0 broken`: the same three routines as before |
| `c-ground-rec`, `c-objects`, `c-enemies1`, `c-enemies1-rec` | FAIL, the same lines as in the whole run |

    test-long: 12 checks: 5 PASS, 7 FAIL, 0 SKIP; not passed: 7; 3485 s (computing 6905, the longest check 2967); load 13.48 before, 10.26 after

So the long form with every line as it is now takes about three hours here (the whole run's 9363 s, and `c-levelrun` 500 s longer with its runs unbroken).
None of these FAILs is a fault of the runner; each is for the area named in the line.

### 2026-12-25, with the sound lines
`nice make test` after the sound chip's change was in the tree and `play` published (apu_glue.c, main.c): `test: 29 checks: 29 PASS, 0 FAIL, 0 SKIP; not passed: 0; 314 s`
(`build/scratch/sound2/make_test.txt`; the runner noted that pc/src/native.c was published meanwhile and is not in that program). The long lines `sound-screens`, `sound-rooms`
and `sound-play` were run by their commands, not through `make test-long`: 8 of 8, 17 of 17 and 1 of 1 runs identical (docs/sound.md, "Against Mesen2").

## What no line proves
Taken from the areas' documents and handoffs, state of 2026-12-24.
- **A level played as a person would.** The rooms of `lockstep-rooms` are entered and played for about ten seconds each. Levels played from their start to their goal exist only as
  recordings of buttons found by a search (`build/play`, docs/play.md): some dozens of the levels, not all, and not the game from power-on to the ending in one piece
  (`tools/play.py --game` was written and never run).
- **States and types that never ran.** docs/parity.md: 19 of the 87 states of a Kong and 17 of the 121 object types were reached by nothing (the recordings of `play` have
  reached some since; `build/play/INDEX.txt` lists what each one saw); 6342 of the 51918 instructions of the listing were never seen running. Their C, where it exists, is compared
  by invented calls at most, or only read. Each area's document lists its routines and instructions that no comparison ran.
- **Routines that are not in C**, or that cannot be compared alone: those that wait for a frame, never return or throw away their return address (docs/frames.md, `tools/left.py`).
- **The sound that comes out.** The sound CPU runs the original's program on LakeSnes. Since 2026-12-25 its memory, the chip's registers and the echo buffer are what Mesen2 has
  in every video frame compared, and the lines `sound*` fail on a difference (docs/sound.md, "Against Mesen2"). Not compared: the samples that leave the mixer (the main and echo
  volume applied, the mute bit): nothing here reads them from Mesen2, so they rest on the voices and the echo being equal and on LakeSnes's last two multiplications.
  The driver in C (`spc`) is still beside the program, not in it. Nobody listened.
- **Real hardware.** The reference is Mesen2. Where it is wrong, everything here is wrong with it.
- **The window as a person meets it**: a real display, a real pad, real sound, an even pace. The tests of pace and sound without gaps failed at a load of 70 to 90 and passed at
  25; the time of a frame failed three times under load and is not proved (docs/frontend.md). A person has to try it.
- **Other computers.** Everything ran on one Linux computer with one compiler. No package, no Windows, no macOS.
- **The data between the two moments** at which `assets-levels` looks at a room, except through the transfers of the plays.
- **That the checks' own kept files are fresh**: logs and pictures of Mesen2 are reused as long as scenario and probe are the same; the dumps and logs behind the `assets-` lines
  are reused until `tools/data_watch.py` and `check_assets.py` make them anew.
