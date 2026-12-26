# Parts, owners, interfaces
Goal: the original as a PC program, and as readable C that explains it. The program is the original's code translated by tools/recomp.py on a runtime (pc/src). Routine after routine is replaced by readable C (c/)
that must do exactly the same; pc/src/native.c compares the two while the game is played.

## Rules
- CLAUDE.md, "Hard rules". Parity mode (`--parity`) is the translated code alone, exact to the clock: nothing anybody adds may have an effect there.
- **Our own work.** Other people's disassemblies, decompilations and ports of the Donkey Kong Country games exist. Do not search for them, open them, copy from them or take names, addresses or tables from them.
  No web search about the inside of this game. If something from there turns up by accident, do not use it, and say so in the report.
- ../dkc2 (the sister project, same author) may be read, never changed, built or run in. What comes from there counts only after a check against this ROM.
- Names are ours, from what the code does. What is only supposed is marked "probably".
- No bytes, text, pictures or tables of the game in a tracked file: C reads tables from the ROM at run time (`rom8/16/24`), by address. A handful of single constants in code is what code is.
- No names, addresses or paths of persons or of this computer.
- Nobody but the lead commits, runs git commands that write, `make disasm`, `make clean`, or edits CLAUDE.md, Makefile, docs/PORT.md, docs/DECISIONS.md, cfg/owners.txt, tools/ of others.
- Each file has one owner (cfg/owners.txt; docs/<area>.md, cfg/labels.d/<area>.txt, cfg/ram.d/<area>.txt, cfg/entries.d/<area>.txt belong to the area). Faults in others' files go into your report: file, line,
  address, fix, evidence. Traps that cost time: a paragraph for docs/TRAPS.md in your report.

## The machine
24 cores and 10 GB of memory, shared with another project's agents: the load is often over 50. At most 2 processes at once per agent, with `nice`; look at `uptime` and `free -m` (stay over 2000 MB available) before anything long.
Commands of about a minute, each with `timeout`; longer work in independent pieces. A time limit that is hit under load says nothing: run that piece again alone. Mesen only through tools/mesen.py.
No windows on the user's screen: SDL_VIDEODRIVER=offscreen, SDL_AUDIODRIVER=dummy.
Stop your own processes by their number, never with pkill -f: other projects run programs of similar names.
Names are unique over all of cfg/labels.d and cfg/ram.d; disasm.py refuses doubles.
The sound chip (pc/3rd/lakesnes) was corrected here on 2026-12-25 (rate counter, the chip's 32 steps a sample): memory, registers and echo buffer are what Mesen2 has in every video frame compared (docs/sound.md, "Against Mesen2").
Scratch: build/scratch/<area>/. Own build: `nice make -s -j2 pc PCB=build/<area> AREA=<area>`: your files from the tree, all others as last published (build/good). The first build compiles the translated code
(2-4 minutes, `timeout 600`, in the background); after that a build takes seconds.
Quicker: `mkdir -p build/<area> && cp -rp build/pc/obj build/pc/s build/<area>/` first, as long as the lead has built build/pc after the last `make disasm`: then only your files are compiled.
When your files compile and pass: `make publish AREA=<area>`. Do that often: others see your functions only then, and only what is published counts.

## Readable C (c/)
c/game.h explains the frame, c/kernel.c is the model for style. In short:
- One C function per routine, with a real name, arguments and results; the original's address and what it does above it. Loops, conditions, structures: no transliterated gotos or register variables. No state in C
  variables: everything lives in W8/W16 memory. Quirks and bugs of the original are kept and explained.
- A name for a field, W16(base + (o)), wraps at 16 bits: W16((u16)(base + (o))). A slot can be $FFFE or $FFFF ("none"); the original then reads below the field, the C without the cast would reach bank $7F.
- Below it `NATIVE(0xADDRESS, name, RTS|RTL, results)`. Results: registers and flags that a caller uses (look at the callers; tools/results.py): A X Y C Z N V AL.
  Name all that are used and none that are not. DB, D, S and the widths are always compared: set cpu.db where the original leaves another one. (OBJ, an object's way to return, is DKC2's and not yet adapted.)
- Other areas' routines: use their published C function if there is one (c/<area>.h); otherwise `original(0xADDRESS, RTL)` with cpu.a/x/y/db/m/xf set as the original has them, wrapped in a static function with a real
  name. Never a second copy.
- Hardware writes in the original's order, with reg8/reg16. A loop that waits for the hardware reads with rd8, so that the clock runs. Routines that wait for a frame (`wai`), that never return, or that throw away their
  caller's return address cannot be C here: leave them, list them, port what they call.
- Scratch memory must end up the same, too, since later code may read it. If that would spoil the C and nobody reads it, still write it, in one line at the end with a comment.
- Only the stack below the entry's stack pointer is not compared.
- `ASSUME(x)`: what the game always keeps to, with the reason beside it. Invented values that break it are no test; a real call that breaks it is a FAIL. Never to hide a difference.

Checks: `timeout 100 .venv/bin/python tools/ccheck.py <area> --exe build/<area>/dkc1_headless --jobs 2 [-v] [--levels 1,22] [--seeds 1-3]` (read its --help) compares each routine with the original while the game is played, with real and
with invented values. Wanted: PASS and all instructions run. FORCED is second best, WEAK needs a look, NODATA is not done. Since 2026-12-24 17:10 it also aims at the limits: every cmp, cpx, cpy of the routine is to be met once with exactly the number it compares with, and one beside it, because "< 8" for "<= 8" in the C shows only there. The last line says how many were met, `-v` names the others: run those routines alone with `--force 200 --seconds 20`, or compare the limit by hand and say so. "Instructions run" counts only runs that were compared, not those that broke an ASSUME; earlier numbers were too high. Since 18:41 two things more. (1) An invented call in which the original runs anything that is not an instruction of the listing is impossible and not counted: it has jumped through a table without such an entry. `NOTCODE` says that a call of the game itself did that: a hole in the listing, tell the lead. (2) `--seconds` is counted in instructions, not in time: the same command gives the same result; "time for invented calls used up" names the routines for which more could help. Limits that the original writes as `and` or `bit` are not aimed at: compare those by hand. `--cover FILE` adds what ran in comparisons to a file, over many runs: only that also counts what lies behind jump tables; use it before saying how much of an area was compared. `--timeout` is computing time. A routine that never comes back (a screen, a frame) has the kind GO, an interrupt IRQ: docs/frames.md. Look at its line `files:`: none of yours may be missing. `tools/playcheck.py --only <area> --exe ...` plays whole
levels with the C in place; `tools/ccov.py` lists lines of C that no comparison ran.
Show once per file that the check can fail: spoil a constant in a build of your own and see it.
An area is accepted when, besides ccheck: `tools/results.py <area>` reports 0; `tools/playcheck.py --only <area>` is identical, with plausible numbers of frames; `tools/replaycheck.py --exe ...` (the 25 recordings of menus, map, shops, bosses and ending; random pads hardly get there) is identical; `tools/ccov.py` was run and the lines that no comparison reached are listed.
PASS counts a routine, not its branches. A FAIL with invented values: NATIVE_STATE=1 prints the state; if the game could be in it the C is wrong, otherwise ASSUME with the reason. "NOT COMPARED" in ccheck: calls that the original does not come back from (the level ends, or it waits for a frame); shown and counted, the rest is compared as usual. The lead repeats this with seeds and planted faults of
the lead's own and looks up some statements of the document in the listing.
A few routines have the same instructions as one of DKC2 at another address (list: build/scratch/lead/same.txt, theirs then ours). Its C may be the start; addresses, constants and tables come from our listing, and it is checked like new C.
Reading: src/bank<NN>.s (NN = bank - $80); a `?` = seen running by nobody yet, only inferred. `.venv/bin/python tools/show.py 00 8080A9 8080F5`, `tools/lin.py ADDR N [m8 x8]` disassembles anything. tools/lua/watch.lua watches memory in Mesen,
tools/shots.py makes pictures. Any level: LEVEL=n (1-229) for the program, `--set LEVEL=n` for tools/mesen.py.
Code that runs but is not decoded, or a table the disassembler missed: cfg/entries.d/<area>.txt (`<address> m8|m16 x8|x16`), and say so in the report.

## Parts
| area | what | range or files | state |
|---|---|---|---|
| kernel (lead) | start, frame, pads, steps, brightness | $808000-$808278, $80A202-$80A2DA, $80A8B7-$80A9A2, $80AF85-$80B01E, $80C11B-$80C225, $80C904-$80C91D | 11 routines compared |
| dispatch | every way to reach code indirectly: tables, scripts, pointers | cfg/jump_tables.txt, cfg/dispatchers.txt, tools/find_entries.py, docs/dispatch.md | done, checked by the lead: tables read again from the ROM, four planted faults found |
| play (was parity) | program against Mesen2; levels from start to goal, what nothing has reached | pc/src/main.c, pc/src/apu_glue.c, tools/pclockstep.py, cover.py, play*.py, tools/lua/lockstep.lua, steps.lua, cfg/scenarios.json, docs/parity.md, levels.md, play.md | done 2026-12-25: 49 recordings of levels from start to goal, identical with Mesen2 and with the readable C; open: TODO.md |
| screens | logos, title, choice of game, map, Cranky and the others, endings | $80B600-$80FFFF without the kernel's ranges | 52 routines, accepted by the lead 2026-12-24: 0 FAIL, 44 PASS with real calls; screens not compared with Mesen2 yet  (now owned by frames) |
| loader | loading a level: pictures, palettes, maps, unpacking; sprites to VRAM | banks $B9, $BB, $BC, $8AB000-$8AFFFF (without the sound CPU's program) | accepted 2026-12-24 |
| levelrun | a level's frame, what is sent in vblank, effects | $808279-$80B5FF without the kernel's | accepted 2026-12-24 |
| player | the Kongs (87 states, table $BF84CA), the animals (ten tables of 19 from $BFC216) | $BF8360-$BFC5A4 | accepted 2026-12-24 (checks), spot-checked by the lead |
| objects | what all objects share: dispatch by type, animation scripts, making of objects, the level's lists, slots | $BF8000-$BF835F, $BE, $B5, $BD | accepted 2026-12-25 00:20; two faults from the long test repaired 03:55 |
| things | object types whose routine lies in $BFC5A5-$BFFDC7 (barrels and so on, probably) | that range | accepted 2026-12-24 22:45 |
| enemies1 | object types whose routine lies in the lower half of $B6 (through the row of `jml` at $BF8360) | $B68000-$B6BFFF | accepted 2026-12-24; three faults from the long test repaired 2026-12-25 03:53 |
| enemies2 | the same, upper half | $B6C000-$B6FFFF | accepted 2026-12-25 00:35 |
| ground | ground, slopes, camera, layers ($81, probably), and what $B8 does | $81, $B8 | accepted 2026-12-24 (checks), spot-checked by the lead |
| sound | the sound CPU's program and data: c/spc_*, tools/spc*, cfg/spc.d/ | loader $8AA342, driver $8AA372, effects $C92D95, songs, samples | accepted 2026-12-24: beside the original, not used by the program (DECISIONS) |
| frontend (with video) | window, sound out, pads, menu, saved states, rewind; the picture | pc/src/sdl_*.c, ui_*.c, settings.*, savestate.*, rewind.*, video*.*, ppu.c | done and published 2026-12-25; a person has to try window, pad and sound (docs/frontend.md) |
| assets | formats of all data, an account of every byte of the cartridge | tools/find_assets.py, check_assets.py, unpack.py, data_*.py, cfg/assets.txt, docs/assets.md, formats.md | done 2026-12-25: every byte is in the account, 0 bytes without an explanation since the evening of 2026-12-25 (4731 before); before that, of it without an explanation (docs/assets.md); open: TODO.md |
| frames | what waits, never returns or throws its return address away: set-ups and frames of all screens, start, NMI; the list of all code not in C | c/frames*, c/screens*, tools/left.py | accepted 2026-12-25 02:20; last change published 03:45 |

## Interfaces of the runtime
pc/src/snes.h: `frontend_vblank()` (a frame is complete: show it, wait, read pads), `frontend_joypad()` (set snes.joy[]), `video_picture()` (pc/src/video.h) (the picture), `apu_take_samples()`, `checkpoint_hook` (the safe moment for states and
rewind), `sw[]` in profile.h (parity or enhanced). A state is taken only at the checkpoint. `hook_mode_change()`: the test's jump into a level, at $8082AF.
