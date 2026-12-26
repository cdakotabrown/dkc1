# Frames: the code that waits, never returns, or drops its return address
C: c/frames*.c, c/frames.h. List of everything that is in no C: `tools/left.py` (below). The screens themselves are described in docs/screens.md, the frame in docs/kernel.md.

## What is in no C: tools/left.py
`.venv/bin/python tools/left.py [--area x | --all | --claims c/file.c] [--cover FILE ...]`. Each instruction of the listing gets the first kind that fits:

| kind | means | how sure |
|---|---|---|
| native | inside a routine with a NATIVE line (tools/ccheck.py's Extent; the walk ends at addresses that C hands back with original(), jump_to() or jump_far()), and a compared call has run it | compared call by call |
| never | inside such a routine, but no compared call has run it (needs a cover file; without one it counts as native) | C that is not proved: a number of its own for each area |
| compared | the original's side of a compared call ran it (`ccheck.py --cover`, bit 8) | compared, as part of a caller |
| comment | reached from an address that a comment of a C file gives as its own | said by the C; to be checked by reading |
| range | only inside a range that a file's top comment names | weakest |
| left | in no C; with the reason read from the code (`wai`, sets the stack, no return, never run, table entry, area running) or written in `WRITTEN` of the tool | |

The numbers that count when all areas are done: `left` 0, or each routine with a reason; `never` with a reason for each run of instructions (docs/coverage.md, made by `tools/left.py --coverage`).

## How C stands for a screen (decided 2026-12-24)
A screen is a set-up that ends in `jmp $80C20B` (which sleeps in a `wai`), and a frame's routine that the NMI jumps to through `$1C`, that sets the stack anew and ends in its own `wai` or in a `jmp` to another screen's set-up. Neither returns.

**Decision: each of them is one C function with a NATIVE line of a third kind, `GO`; the `wai` itself stays the runtime's.** The C does the whole frame and ends by saying where the game goes on (c/frames.h):
- `wait_at(0x80F3D1)`: at this `wai`. The translated `wai` then runs: picture, sound, pads, the checkpoint for saved states and rewind, the NMI.
- `jump_to(COPYRIGHT_SCREEN)`, `jump_far()`: at another routine (`jmp`, `jml`). The runtime enters it; if it has C, that runs. A set-up is not called as a C function from a frame: the comparison of the frame ends where the original enters the set-up.
- `new_stack(0x01FF)`: the stack pointer as the original sets it. `frame_over(address)`: "the logic of this frame is done", at the place where the translated code says it (the last instruction before the `wai`, or the branch to it: tools/recomp.py, build/logic_done.json); fingerprints, recordings and the pokes of scenarios hang on it.
- the NMI ($80A976) and its routine while a level's logic runs ($80A98E) are of a fourth kind, `IRQ`: they end where they jump through `$1C`, or behind `rti`.

Reasons:
1. **Saved states stay possible.** A state is taken inside the `wai` (timing.c, op_wai). When the `wai` runs, the C function has returned: nothing of it is on the computer's stack, and all it knows is in the console's memory. A state taken there goes on in the `wai`, the NMI comes, and the frame's C is entered from the top. The same reason forbids the other way (a C loop `for (;;) { frame(); wait(); }` like a PC program's main loop): its place in the loop would live on the C stack.
2. **The original has no other structure.** There is no main loop to imitate: the NMI is the loop, `$1C` is the state. One function per frame says exactly that.
3. **It can be compared call by call**, like every other routine: the original runs from the routine's entry to the `wai` (or to the entry of the next GO routine), the C runs on the same state, and all memory, the registers of the picture, the order of the hardware writes, S, D, DB and the address where the game goes on must be equal.
4. A screen left from deep inside (`$80D3CB`: the Kong walks off the map inside two calls) needs no `longjmp`: the C returns a result up to the frame, which jumps.

What it costs, and what is not compared:
- **The dead stack.** A frame's routine sets S ($01FF; $02FE in $80DA98, $80DEAC, $80EA43, $80F848, $80FBFB). The bytes between the lowest place the original's pushes reached after that and S at the end hold return addresses of calls that are over. The C makes those calls as C calls and has nothing to write there, so these bytes are left out of the comparison of a GO routine; everything above S at the end is compared. With S = $02FE they lie in the buffer of sprites (sprites 54-63): docs/screens.md "Stack". tools/playcheck.py and replaycheck.py clear the same bytes in both plays (main.c, tidy_dead_stack).
- **A, X, Y and the flags at the `wai`** are pushed by the NMI and never pulled again (the frame's routine drops the stack). They can still be seen: on the screens with the stack at $02FE the pushed bytes lie in the buffer of sprites and reach OAM for one frame (docs/screens.md, "Stack"), and A reaches a DMA register ($4318). Only $80A98E pulls them: it returns into logic that was interrupted, which cannot happen to C (it takes no console time).
  Since the runtime of 2026-12-24, 23:56, the call-by-call check compares them: X, Y, A's high byte, carry and overflow at every `wai`; A's low byte, n and z when the NMI's pushes lie outside $0100-$01FF; all of them at the entry of the next GO routine. **Decided by the lead: the original's registers are the reference, each from the listing.** So every way out of a set-up or a frame leaves them as the original does: with `lda()`, `cmp()`, `adc()`, `sbc()`, `bit_imm()` (c/frames.h) where the listing has that instruction and the C needs nothing from it but the flags, and with a line `cpu.x = ...` and its reason where a loop's counter is left over. A C function of another area leaves nothing in the registers; what its original leaves is set by a wrapper of this area, written from that routine's listing (c/frames.c: `screen_pads`, `fade`, `palettes`, `song`, `tune`, `samples_and_song`, `voice`, `queued_tiles`, `dice`, `game_saved`, `keep_game`, `game_erased`, `game_continued`, `turn_changed`, `player_changed_on_map`; c/frames_map.c: `place_name`, `animation_run`; c/screens.c: the end of `build_sprites`, `run_actors`, the moves; c/screens_draw.c: the texts and the wave). What is not followed is listed under "Open".
- In `NATIVE=check` the original runs in the interpreter, which does not tell the program that a frame is over; native.c does it after the comparison, one instruction later than the translated code. Fingerprints of a check run are therefore not those of a play.
- C that waits for `original()` when the game reaches a GO routine (a level's step that loads the next level and sleeps; the pause left with Select) is dropped: the game goes on from the top (native.c, `inside_original`). So a `wai` may run while such C is still on the computer's stack, but nothing ever returns into it: behind every `wai` the NMI enters a GO routine. The one exception would be a `wai` with `$1C` = $A98E; no code sets that (LevelFrame stores $80A9 before it sleeps, $80810E gets its routine in A, and all callers pass a frame's routine).

## The runtime's part (lead's files; both patches of this area were applied and published on 2026-12-24)
c/game.h: `GO = 4`, `IRQ = 5`. tools/stage.py: the NATIVE line takes them. pc/src/native.c:
- run_c: a GO or IRQ routine sets g_pc, K and S itself;
- run_original: ends at a `wai` (not run), at the entry of another GO routine, for IRQ behind `jmp (abs)` or `rti`; notes the lowest S since the last `tcs`/`txs`;
- compare: the stack rule above, and "goes on at" must be equal;
- the C's side of a comparison: when it calls original() and that reaches a `wai` or a GO routine, the C's run is over there (`NATIVE_SANDBOX`), as the original's was;
- NATIVE=1: a GO routine reached while C waits inside original() goes on from the top (game_go_on);
- native_frame_over(): hook_logic_done() from C;
- no forced calls (invented stack) for these kinds.
- `original_from(address, kind, return address)`: as original(), but the stack holds the return address that the original's call pushes, not a marker. For a routine that may not
  come back: a level's step (`jsr (StepRoutine,x)` at $8080C5) that loses a life, leaves the level or sleeps inside leaves $80C7 at $01FE; with the marker these two bytes
  differed, and a step that sleeps would have returned to the marker's address after the NMI.
- the test's change of the level at $8082AF (LEVEL, also of a recording) is made by the translated code only: a call of the original's side that reaches it while the change
  is still owed is not compared (`hook_mode_change_waits()`), and counted as that.

Rules for the C of such a routine, each learnt from a FAIL:
- it never calls another GO routine as a C function; it says `jump_to(address)`. Parts without a NATIVE line of their own (start_screen $80C20B, start_level_frames $80810E,
  back_to_map $808179) are plain functions.
- registers that the code behind it reads without loading them must be as the original's: A at the `wai` of the intro and the logo (stored into `$4318` by the next frame);
  carry, overflow, zero and sign at a level's step; DB after `pea $80B9; plb ... plb` (the second pull makes it $80).
- a 16 bit store to a register writes two registers (`reg16`), and the order of the writes counts.
- a call that can leave from deep inside (RunActors with a Kong of the map) is told its return address, so that the stack is the original's when it leaves.

## Screens in C
All of them, since 2026-12-24. Files: c/frames.c (the helpers), frames_kernel.c (start, NMI, the level's frame, the ways out of a level), frames_logo.c, frames_intro.c, frames_title.c
(copyright, title, title over water), frames_choice.c (choice of game), frames_menu.c (game over, number of players, language, the two warnings), frames_map.c (both maps, the Kongs on
them), frames_houses.c (Cranky, Funky, Candy). RunActors ($80CEE0) is in c/screens.c. What the screens do is in docs/screens.md.

Not in C, with the reason: LoadLevel's head $808279-$8082AD (21 instructions, levelrun's): the test's change of the level sits between it and its end $8082AF, which is in C.

`build/scratch/frames/allcheck.sh`: `tools/ccheck.py "frames*,run_actors"` on 48 recordings in six parts, summed. Columns: calls of the game that were compared; calls with invented
memory that were possible; forced; differences.

| routine | name | file | real | invented | forced | differences |
|---|---|---|---|---|---|---|
| $808000 | start | c/frames_kernel.c | 48 | 0 | 0 | 0 |
| $808047 | restart | c/frames_kernel.c | 49 | 776 | 0 | 0 |
| $808070 | enter_level | c/frames_kernel.c | 46 | 353 | 0 | 0 |
| $8080A9 | level_frame | c/frames_kernel.c | 19822 | 68639 | 0 | 40 | not compared (the original does not come back): 27
| $80812F | lose_life | c/frames_kernel.c | 16 | 344 | 0 | 0 |
| $808157 | leave_for_map | c/frames_kernel.c | 28 | 2428 | 0 | 0 |
| $8081BF | next_step_far | c/frames_kernel.c | 0 | 18906 | 31008 | 0 |
| $8081C3 | start_step_list_far | c/frames_kernel.c | 0 | 10332 | 19188 | 0 |
| $80822C | begin_level_steps | c/frames_kernel.c | 0 | 12492 | 12492 | 0 |
| $809ADA | step_nothing | c/frames_kernel.c | 0 | 31392 | 31392 | 0 |
| $80A920 | clear_upper_memory | c/frames_kernel.c | 0 | 31392 | 31392 | 0 |
| $80BA4E | logo_screen | c/frames_logo.c | 49 | 0 | 0 | 0 |
| $80BC9E | logo_frame | c/frames_logo.c | 16340 | 368377 | 0 | 0 |
| $80C1F8 | merge_pads | c/frames_kernel.c | 0 | 24480 | 24480 | 0 |
| $80C963 | intro_screen | c/frames_intro.c | 51 | 408 | 0 | 0 |
| $80CC69 | intro_frame | c/frames_intro.c | 4212 | 115898 | 0 | 0 |
| $80D478 | waving_title_screen | c/frames_title.c | 2 | 16 | 0 | 0 |
| $80DA98 | waving_title_frame | c/frames_title.c | 697 | 1348 | 0 | 0 |
| $80DE2E | game_over_screen | c/frames_menu.c | 1 | 0 | 0 | 0 |
| $80DEAC | game_over_frame | c/frames_menu.c | 88 | 693 | 0 | 0 |
| $80DF31 | player_choice_screen | c/frames_menu.c | 42 | 336 | 0 | 0 |
| $80E047 | player_choice_frame | c/frames_menu.c | 2109 | 24567 | 0 | 0 |
| $80E12B | overview_map | c/frames_map.c | 50 | 102 | 0 | 0 |
| $80E1BE | map_of_place | c/frames_map.c | 71 | 3660 | 0 | 0 |
| $80E677 | map_frame | c/frames_map.c | 12944 | 142375 | 0 | 0 |
| $80E999 | wrong_console_screen | c/frames_menu.c | 0 | 0 | 0 | 0 |
| $80E9D1 | wrong_cartridge_screen | c/frames_menu.c | 0 | 0 | 0 | 0 |
| $80EA43 | warning_frame | c/frames_menu.c | 0 | 0 | 0 | 0 |
| $80EA57 | cranky_screen | c/frames_houses.c | 4 | 0 | 0 | 0 |
| $80EE54 | cranky_frame | c/frames_houses.c | 2383 | 10206 | 0 | 0 |
| $80EF8D | candy_screen | c/frames_houses.c | 5 | 0 | 0 | 0 |
| $80F0F3 | candy_frame | c/frames_houses.c | 1025 | 10419 | 0 | 0 |
| $80F228 | copyright_screen | c/frames_title.c | 46 | 368 | 0 | 0 |
| $80F29C | copyright_frame | c/frames_title.c | 4837 | 37971 | 0 | 0 |
| $80F302 | title_screen | c/frames_title.c | 46 | 368 | 0 | 0 |
| $80F387 | title_frame | c/frames_title.c | 7208 | 41053 | 0 | 0 |
| $80F3D4 | funky_screen | c/frames_houses.c | 2 | 0 | 0 | 0 |
| $80F592 | funky_frame | c/frames_houses.c | 606 | 3376 | 0 | 0 |
| $80F6BF | game_choice_screen | c/frames_choice.c | 49 | 400 | 0 | 0 |
| $80F848 | game_choice_frame | c/frames_choice.c | 4512 | 66660 | 0 | 0 |
| $80FB8F | language_screen | c/frames_menu.c | 1 | 23 | 0 | 0 |
| $80FBFB | language_frame | c/frames_menu.c | 112 | 929 | 0 | 0 |

Not in the tool's list, compared all the same: nmi $80A976 and nmi_while_logic_runs $80A98E (`tools/ccheck.py "nmi,nmi_while_logic_runs" --replays travel22 -v`: 920 and 2 real calls
compared, 0 differences, 10 of 10 instructions; the two real calls of $80A98E come when a level is loaded: the logic runs longer than a frame, and the runtime gives it its NMI),
reset_draw_order $80A202, clear_vram $80A8C2, set_up_oam_dma $80A94D (tools/left.py with the cover files: all their instructions ran in compared calls).

level_frame: 0 differences in 19822 real calls; 40 in 68639 calls with invented memory. Its wrapper says what the step of a running level relies on: `ASSUME(StepRoutine != RUN_LEVEL ||
(types_possible() && states_possible()))`: the type of each of the 57 objects is below 121 (the jump table $BF817C has 121 entries, cfg/jump_tables.txt) and a Kong's state below 87
($BF84CA). c/levelrun_frame.c also assumes that the place of an animation's script ($116D) is in the ROM or below $100; real calls of the last boss break that (recording beatlast),
so it is not assumed here, and it is wrong there (levelrun's file). What is left, by kind: "the C: brk executed at" $30001F (4), $816957 (3), $9744C0 (1); one byte of VRAM (3, e.g.
V0214: 08/AE); an object's X and Y (1); 28 more in the six recordings of part 6, of which only the first are printed (travel43, travel109: the same kinds). States printed with NATIVE_STATE=1
(build/scratch/frames/state.py): invented words of the camera ($EF, $F1), of single objects ($0D4D, $0D9D, $1724), of the level's number ($3F). None is in the frame's 43 instructions:
levelrun's `run_level` ($809723), checked alone, differs in the same way (travel43, seed 3: 25 bytes of the buffer of sprites). Probably the invented state makes code of the level read
bytes below the stack pointer or scratch of page 0 that differ between C and original by design (the dead stack), and what it reads goes to VRAM or becomes a jump. Not proved: the runs
are not the same twice when the set of routines checked differs, so one call could not be repeated alone. For `checks`: an invented call in which the original reads a byte of
$0100-$01FF below S that this call did not write could be counted as impossible.

## Checked by
All on 2026-12-24 after 22:34, on the state published at 22:33 (build/frames, built by the real Makefile; the runtime published at 21:28). Lines as printed.
- call by call: the table above (`build/scratch/frames/allcheck.sh`, six parts, in build/scratch/frames/all_N.txt): 0 broken runs; in each part `1 FAIL`, level_frame, invented memory only.
- the same over six recordings of buttons made with our program (build/scratch/frames/recs, made by mk_recs.py through PLAY=1; `recall.sh`): nothing pressed until the title over water
  ends (idle2); the choice of players, each line reached going round both ways, then left alone until the intro (choice, two pads); the choice of game until its counter wraps at $FFFF
  (counter, 66750 frames); the choice of game left alone, the intro, Start in the intro (second); two Kongs walking left and right on the map after the first level (mapwalk); a contest
  lost by both players, two game overs (lost). Last lines: 0 FAIL in each but mapwalk with all calls compared (`--samples 1000000`): 1 FAIL, level_frame, 2 invented calls as above.
  ccheck compares the first 400 calls of a routine in a run unless --samples says more: what comes late in a long recording needs it.
- plays with the C in place against the original's code, all published C: `tools/replaycheck.py --only frames`: 68 of 68 recordings identical, 54465 fingerprints (every 5th logic frame).
  `build/scratch/frames/replay1.py` (the same with a fingerprint in every logic frame): 68 of 68 recordings identical, 272499 fingerprints. `build/scratch/frames/reccheck.py --every 1`
  on the six recordings of buttons: 6 of 6 recordings identical, 95494 fingerprints. `tools/playcheck.py --only frames --levels 1,22,104`: 4 of 4 plays identical, 2100 fingerprints, 42091 calls of C.
- against Mesen2's logs with the C in place, in three links (build/scratch/frames/chain.py, on the state published before, 21:45; chain_2145.txt): Mesen's log = our translated code
  with console timing in 50 of 51 recordings that are not rooms (level:12 seed 2 never reached its level, known); console timing = frame by `wai` in 50 (28 wholly; 21 differ in CGRAM
  only, 1 in CGRAM and one frame of OAM: the fingerprint is taken in the middle of a picture in one and at its end in the other, and HDMA writes colours 0 and 1 line by line);
  translated = C in every frame: 44, and 6 with one frame of OAM different. Those six were the registers at the `wai` (above); after the repair replay1.py has all identical.
  The chain was not repeated after the repair, and the rooms (229) were never run through it.
- the two warnings, in the test build build/frames/t (build/scratch/frames/b.sh; mkbus.py makes its bus.c from the published one: `FRAMES_TEST=pal` names a console for 50 pictures,
  `FRAMES_TEST=battery` a battery memory without mirror): wrong_console_screen 1 real call, wrong_cartridge_screen 1, warning_frame 964 + 1242 compared, 0 differences.
- unused_third_warning_screen ($80E9B5, nothing leads there), 2026-12-25: in a copy whose console names itself one for 50 pictures (pc/src/bus.c, $213F) and whose `native_call` takes $80E9B5 where the game
  goes to $80E999: `ccheck.py unused_third_warning_screen --replays start --sweep`: 1 PASS, 9 comparisons, 0 differences, 49 of 51 instructions; two planted faults (length $0382, place $20A0): 2 of 2 FAIL.
  An ordinary run gives NODATA: no play reaches it.
- planted faults, copies only, built into build/frames/t. The predecessor's 18 (faults.py): 10 found by ccheck, 1 by replaycheck, 7 by nothing. Those seven again with the recordings
  of buttons (faults3.py, faults3.txt): all 7 found by reccheck (C in place against the original, every frame; for A at the `wai` with a fingerprint of the DMA registers that only
  the test build prints, FRAMES_TEST_DMA=1), 3 of them also by ccheck with a real call. 14 more of the successor's choosing (faults4.py, faults4.txt, faults4b.txt), 8 of them in
  c/screens*.c: 8 found by ccheck (2 by a real call, 6 by invented memory only), 2 by the plays in every frame (X and Y at the `wai` of the maps' and the intro's set-up), 4 by nothing:
  the end of the scrolling ($E000 met exactly or passed: the same lines either way but at the last line), the wrap of Cranky's sayings at $4A (reached only after the sixth, when it is
  no longer used), a Kong at Candy's with animation $38 (no recording has it), X in place_world_picture (overwritten by the set-up's last lines). The third is a real hole: read only.
- tools/ccov.py (build/frames/cov; the runs of allcheck.sh and of the recordings of buttons once more for `frames*,screens*`, the menus' and houses' recordings with every call
  compared, build/scratch/frames/covround.sh, cov.txt): frames 55 of 1657 lines never run in a comparison, screens 1 of 584 (the "none is free" of find_free_actor). The 55: 38 are
  the warnings (compared in the test build only, which is not measured), 17 in c/frames_houses.c: Cranky's last words in a contest, his greeting after a first visit, Candy's
  sentence after saving, Funky's sentence, Funky's left without flying. Those 17 are read only. A seventh recording of buttons, start2 (Start on the title over water), was made for
  a path this showed: identical in the play, 0 FAIL call by call.
- `tools/results.py frames`: 0 of 47 routines with a register or flag that callers read and the NATIVE line does not name; `screens`: 0 of 53. It says nothing about the registers at a `wai`.
- tools/left.py with the cover files of these runs (docs/coverage.md): screens 0 in no C, 178 instructions in NATIVE routines never compared; kernel 7. The list: `tools/left.py --never screens`.
  28 of them are the `wai` and `bra` of 14 frames (the runtime's, by design). 12 are single instructions behind a limit that nothing ever reached (the logo's $80BE79 and $80BEA7 - the second cannot be reached: the number before it is at most $0CE0 -,
  the intro's three clamps to 31, flicker_lights' two, the 5999 minutes $8080E3, the 27th song $80F96D, line 4 of the choice of game $80FACC): the C has each of them, read. The rest was read against the listing by the successor,
  line by line, and found equal: Cranky's last words in a contest $80EB5B-$80EC14 and his greeting after a first visit $80EC5A-$80EC81, place_other_team $80E386-$80E3AC, the second
  player's colours $80EDE1, Candy's sentence after saving $80F083, Funky's "seen" sentence $80F4F6-$80F53D and the turning of the Kongs $80F646, the language's lines $80FC44-$80FC5C,
  find_free_actor's "none" $80E66D, the third warning's end. The title over water's end $80DB16 runs in the recording idle2 and is compared there by the play, not call by call.

### 2026-12-25, 01:26: with the registers at the `wai` compared (runtime of 2026-12-24, 23:56)
On the state published at 01:26 (built first as build/frames/t, the published rest with this area's files; part 1 and four recordings repeated on build/frames). Lines as printed.
- `build/scratch/frames/allcheck.sh`, six parts: 29, 33, 24, 23, 28, 24 PASS and 4, 4, 5, 3, 3, 4 FAIL of 48 routines, 0 broken runs; `sumall.py`: 42 routines; 78190 real
  calls compared, 1282041 invented, 161351 forced, 60100 differences. The FAILs: title_frame, intro_frame, language_frame, candy_frame (real calls), game_choice_frame and
  cranky_frame (invented), all in the overflow flag alone, which the kernel's read of the pads does not keep ("Open"); level_frame, 5 invented calls, memory ("Open").
- the same with the one line in a copy of c/kernel.c (test build): 33, 36, 28, 26, 31, 27 PASS and 0, 1, 1, 0, 0, 1 FAIL; 9 differences: map_of_place 3 invented (v of the map's
  sums; repaired after that run, `tools/ccheck.py frames_map,frames_kernel` on part 2's recordings: 0 FAIL) and level_frame as above.
- the twelve recordings of buttons call by call with that line (`recall.sh`; flight2 with its forced links): 0 FAIL in eleven; `choice`: 1 FAIL, player_choice_frame, one
  invented call, v ("Open").
- `tools/results.py frames`: 0 of 47; `screens`: 0 of 53. `tools/playcheck.py --only frames --levels 1,22,104`: 4 of 4 plays identical, 2100 fingerprints, 42091 calls of C.
  `tools/replaycheck.py --only frames --every 1`: 85 of 85 recordings identical, 383812 fingerprints. `reccheck.py --every 1`, eleven recordings: 11 of 11 recordings
  identical, 129165 fingerprints; flight2: 1 of 1 recordings identical, 9589 fingerprints.
- level_frame with `assume_level_step()` (c/levelrun.h) in its wrapper: of the 40 invented differences 5 are left in the six parts (3 in part 3, 2 in part 6); the earlier
  count of 0 was read from the first three lines printed for each routine, which were register differences then.
- the draw order is now assumed to hold each actor once (c/screens.c, sort_by_depth: $80A202 fills it, the two places that write it afterwards exchange entries).

## Compared, routine by routine (2026-12-24, 23:55)
"606 of 1332 instructions" of map_frame and "178 never compared" are two different counts. tools/ccheck.py counts for a routine everything that is reached from its entry without a
`jsr`; a frame's `jmp` into the set-up of the next screen is followed, so map_frame's 1332 hold both maps' set-ups, the level's entry and more, which are routines with NATIVE lines of
their own (a comparison of the frame ends where the next GO routine is entered). tools/left.py gives each instruction to one routine. The table has both: "ccheck counts", and "own"
(the walk stops at the entry of every other NATIVE routine; build/scratch/frames/covtab.py). The Kongs on the map ($80D14C, $80D353, $80D3CB) have no NATIVE line: they are C functions
called by run_actors and compared inside its calls and the map frame's; left.py had them as "held by a comment" (38 instructions), which hid that half of $80D14C had never run.
"buttons only": the 13 recordings of buttons of build/scratch/frames/recs, each with seeds 1-5 and every call wanted (`recall.sh`, SEEDS=2-5 SAMPLES=1000000; cover_rec.bin, cover_all.bin).
"all": with Mesen's recordings (allcheck.sh, cover.bin; the houses' with every call, cover_big.bin), the warnings in the test build (cover_warn.bin) and the forced flight (cover_forced.bin).
native.c leaves out one real call in four at random once three were compared (line 682), whatever --samples says: a frame that comes once (a step begins, a screen is left) is
compared in a run with probability 3/4. Several seeds close that: the bends of the map were compared only with seeds 2-5.

| routine | name | file | ccheck counts | own | own compared, buttons only | own compared, all | not compared | limits | met exactly, buttons only | met exactly, all |
|---|---|---|---|---|---|---|---|---|---|---|
| $808000 | start | frames_kernel.c | 294 | 53 | 53 | 53 | 0 | 0 | 0 | 0 |
| $808047 | restart | frames_kernel.c | 241 | 17 | 17 | 17 | 0 | 0 | 0 | 0 |
| $808070 | enter_level | frames_kernel.c | 33 | 33 | 31 | 31 | 2 | 0 | 0 | 0 |
| $8080A9 | level_frame | frames_kernel.c | 43 | 43 | 40 | 40 | 3 | 2 | 1 | 1 |
| $80812F | lose_life | frames_kernel.c | 556 | 17 | 17 | 17 | 0 | 1 | 1 | 1 |
| $808157 | leave_for_map | frames_kernel.c | 539 | 37 | 37 | 37 | 0 | 9 | 9 | 9 |
| $80A976 | nmi | frames_kernel.c | 1 | 1 | 1 | 1 | 0 | 0 | 0 | 0 |
| $80A98E | nmi_while_logic_runs | frames_kernel.c | 9 | 9 | 9 | 9 | 0 | 0 | 0 | 0 |
| $80BA4E | logo_screen | frames_logo.c | 224 | 224 | 220 | 222 | 2 | 1 | 1 | 1 |
| $80BC9E | logo_frame | frames_logo.c | 728 | 481 | 475 | 475 | 6 | 34 | 30 | 30 |
| $80C963 | intro_screen | frames_intro.c | 259 | 259 | 257 | 257 | 2 | 0 | 0 | 0 |
| $80CC69 | intro_frame | frames_intro.c | 569 | 266 | 238 | 261 | 5 | 16 | 11 | 12 |
| $80CEE0 | run_actors | frames (screens.c) | 14 | 14 | 14 | 14 | 0 | 1 | 1 | 1 |
| $80D14C | actor_first_on_map | frames_map.c, in run_actors | 731 | 214 | 203 | 203 | 11 | 18 | 16 | 16 |
| $80D353 | actor_follower_on_map | frames_map.c, in run_actors | 571 | 54 | 54 | 54 | 0 | 2 | 2 | 2 |
| $80D3CB | walk_on_map | frames_map.c, in run_actors | 517 | 21 | 21 | 21 | 0 | 0 | 0 | 0 |
| $80D478 | waving_title_screen | frames_title.c | 106 | 106 | 104 | 104 | 2 | 1 | 1 | 1 |
| $80DA98 | waving_title_frame | frames_title.c | 442 | 65 | 63 | 63 | 2 | 7 | 6 | 6 |
| $80DE2E | game_over_screen | frames_menu.c | 54 | 54 | 52 | 52 | 2 | 0 | 0 | 0 |
| $80DEAC | game_over_frame | frames_menu.c | 822 | 73 | 71 | 71 | 2 | 9 | 9 | 9 |
| $80DF31 | player_choice_screen | frames_menu.c | 96 | 96 | 94 | 94 | 2 | 1 | 1 | 1 |
| $80E047 | player_choice_frame | frames_menu.c | 783 | 84 | 82 | 82 | 2 | 6 | 5 | 5 |
| $80E12B | overview_map | frames_map.c | 452 | 452 | 439 | 439 | 13 | 9 | 9 | 9 |
| $80E1BE | map_of_place | frames_map.c | 496 | 463 | 450 | 450 | 13 | 9 | 9 | 9 |
| $80E677 | map_frame | frames_map.c | 1332 | 264 | 260 | 260 | 4 | 28 | 28 | 28 |
| $80E999 | wrong_console_screen | frames_menu.c | 51 | 51 | 10 | 49 | 2 | 0 | 0 | 0 |
| $80E9D1 | wrong_cartridge_screen | frames_menu.c | 50 | 50 | 10 | 48 | 2 | 0 | 0 | 0 |
| $80EA43 | warning_frame | frames_menu.c | 9 | 9 | 0 | 7 | 2 | 0 | 0 | 0 |
| $80EA57 | cranky_screen | frames_houses.c | 312 | 312 | 10 | 246 | 66 | 6 | 0 | 2 |
| $80EE54 | cranky_frame | frames_houses.c | 619 | 136 | 11 | 132 | 4 | 7 | 0 | 7 |
| $80EF8D | candy_screen | frames_houses.c | 135 | 135 | 10 | 121 | 14 | 1 | 0 | 1 |
| $80F0F3 | candy_frame | frames_houses.c | 735 | 121 | 0 | 119 | 2 | 10 | 0 | 8 |
| $80F228 | copyright_screen | frames_title.c | 51 | 51 | 49 | 49 | 2 | 0 | 0 | 0 |
| $80F29C | copyright_frame | frames_title.c | 415 | 38 | 36 | 36 | 2 | 1 | 1 | 1 |
| $80F302 | title_screen | frames_title.c | 58 | 58 | 56 | 56 | 2 | 0 | 0 | 0 |
| $80F387 | title_frame | frames_title.c | 81 | 30 | 28 | 28 | 2 | 1 | 1 | 1 |
| $80F3D4 | funky_screen | frames_houses.c | 167 | 167 | 136 | 136 | 31 | 1 | 1 | 1 |
| $80F592 | funky_frame | frames_houses.c | 619 | 117 | 106 | 115 | 2 | 8 | 7 | 7 |
| $80F6BF | game_choice_screen | frames_choice.c | 130 | 130 | 115 | 128 | 2 | 1 | 0 | 0 |
| $80F848 | game_choice_frame | frames_choice.c | 1225 | 367 | 305 | 361 | 6 | 24 | 17 | 20 |
| $80FB8F | language_screen | frames_menu.c | 49 | 49 | 10 | 47 | 2 | 1 | 0 | 1 |
| $80FBFB | language_frame | frames_menu.c | 187 | 57 | 0 | 51 | 6 | 3 | 0 | 2 |
|  | all |  | 14805 | 5278 | 4194 | 5056 | 222 | 218 | 167 | 192 |

Own instructions not compared, all 222, named:
- 2 each, the `wai` and its `bra`, the runtime's by design: $80F5 (the level's, counted under enter_level, level_frame, cranky_frame), $C223 (start_screen's, under each of the 18 set-ups),
  $C0D4, $CEDD, $DB35, $DF2E, $E128, $E8BE, $EA54, $EF8A, $F225, $F2FF, $F3D1, $F6B6, $FB8C, $FC8A: 72 in the table's sum.
- actor_first_on_map $D279-$D282, $D28A-$D29A (11): the way with a bend between place $BF and Funky's $F4 in the first world. Reached by: a recording that finishes level $BF (191) and
  walks up; build/play has none. The other two bends ($16-$0C, $EE-$EA, both ways) are compared now (bends22, bends12).
- overview_map and map_of_place $E386-$E3AD (11, counted twice): place_other_team, a contest in which the other player's Kong stands on the same map. Reached by: a contest in which
  both players have finished a level; `lost` only loses lives.
- cranky_screen $EB5B, $EB7C-$EC16 (46): his last words in a contest; $EC5A-$EC81, $ECAC (18): the greeting after a first visit and the wrap of the sayings. candy_screen $F083-$F0A0 (12):
  the sentence after saving. funky_screen $F4F6-$F53F (29): the sentence after a flight. Reached by: a played game that walks to the houses twice; the ending in a contest.
- language_frame $FC44-$FC4B, $FC5C (4): Up at the first line, Down at the last. game_choice_frame $F96D (the 27th song), $FACC (Left on line 4). Reached by: a recording with the codes
  of the music test and of the language (Mesen's recordings codes and language press other buttons).
- single instructions behind a limit that the arithmetic before it never reaches in the frames the game shows: logo $BE79, $BEA7; intro $CDAF, $CDC2, $CDE1; the 5999 minutes $80E3.
  Logo and intro take no input: every run is the same, and all of it was compared.
Limits never met exactly, all 26: $80DE (5999 minutes); logo $BE74, $BEA2, $BF52, $C008 and intro $CD14, $CDAB, $CDBE, $CDDD (as above: the same numbers in every run); $D274, $D285
(the bend at $BF); $DAB9 (the word at $807FFC against $8000: nothing answers there, docs/screens.md); $E106 and $FB32 (1200 idle frames, asked when the picture is dark: the counter
has gone on during the fade, so it is never equal; the fault `<` to `<=` there changes nothing, faults5 number 4); $EB56, $EB64, $EBFB, $ECA7, $F1AA, $F204, $F649 (the houses' branches
above; $F204 is Candy with animation $38); $F795 (the choice's last line of text); $F968, $FAA4, $FAC7 (27th song, Up over the erase line, Left on line 4); $FC57 (the language's last line).

The lead's check of 23:25 (`x -= 0x0201` in across_maps for a place on the map to the left): no recording had a goal on a neighbouring map. Now: `cross` (after level 10, by buttons:
from Funky's $F8 on map 9 right to $36 on map 10 and back left) finds it: `reccheck.py --every 1 cross`: "first difference at logic frame 8107"; ccheck with REC=cross: map_frame and
run_actors FAIL by a real call (build/scratch/frames/faults5.py 0, faults5.txt). `flight`: Funky's flight by buttons (after level 10: into Funky's, B, the island in the barrel, B,
landing). To an earlier world buttons cannot get tonight: in a game begun at a level the island has no ways. So a forced situation, `flight2`: the same recording up to Funky's,
then ten bytes written in the test build (FRAMES_TEST_POKE, the list in recs/flight2.poke): the links of the island's places $EC-$ED-$E9-$E8-$E7-$E6 in the table of ways $7EFC00,
each way both ways. Why the game can be in that state: these links are what it writes itself when a world's boss is beaten (seen in the recording of boss 224: $EC gets $ED and $ED
gets $EC), and a game that stands at Funky's in the world of $E6 by playing has beaten the worlds before it. The barrel then flies $E6-$E7-$E8-$E9-$ED-$EC by buttons and lands in the
first world: `reccheck.py --every 1 flight2` (test build): 1 of 1 recordings identical, 9589 fingerprints; ccheck seeds 1-4: 0 FAIL but level_frame (invented).
Five more faults on branches few recordings take, in five files (faults5.py 1-5): Funky's table of goals read one too far (frames_houses.c): found by a real call and by the play
(flight); the contest's change of turn inverted (frames_kernel.c): real call and play (lost); the second intro's Start read from another bit (frames_intro.c): by the play (second),
by a real call only with seeds 1-6, not with seed 1 (the one-in-four rule); the choice of players' idle limit `<` to `<=` (frames_menu.c): found by nothing, and changes nothing
(above); the choice of game's idle limit one later (frames_choice.c): by the play (second) and by invented calls. All 13 recordings with the published program:
`reccheck.py --every 1`: the lines are in "Checked by".

## 2026-12-25, evening: the houses, the flight and a contest by real calls
No C changed. Recordings of buttons made for this (`build/scratch/fin_screens/recs/`, made by `build/scratch/fin_screens/mk.py`; run with `build/scratch/fin_screens/rec1.sh <name> <routines>
<seeds>`, which is `tools/ccheck.py` with `REC=`), all with the published C, 0 FAIL in every run:

| recording | frames | what it adds | result |
|---|---|---|---|
| `build/play/funky.rec` | 46102 | Funky's flight (frames 45242-45423) | funky_frame: 144 real calls compared, 0 differences: the flight is no longer forced only. 6 PASS, 1 FORCED, 2 NODATA (no Cranky, no Candy in it) |
| houses.rec | 50970 | funky.rec, then Cranky twice, Funky after the flight, the bend $BF-$F4 both ways, Candy, saving, Candy again | 13 routines: 12 PASS, 1 FORCED (place_kongs), 0 NODATA, 45895 comparisons |
| onediddy.rec, onedk.rec | | Funky's with one Kong | 6 PASS each |
| music.rec | | the code of the music test, Select 29 times | game_choice_screen, game_choice_frame PASS (the 27th song, $80F96D) |
| crankywrap.rec | | 11 visits at Cranky's, until his sayings begin again ($80ECAC) | 5 PASS; real calls only, `--levels 12` |
| contest3.rec | 15579 | a contest: both players finish a level, one loses a life, the second visits Cranky | 10 routines PASS with seeds 1 and 2, real calls only; `nmi_while_logic_runs` ($80A98E): 6 real calls, 5 compared, 0 differences, 9 of 9 instructions; nmi 11736 compared |

`build/play/game.rec` visits no house (map and levels only) and was not run here.
`tools/left.py --never screens` with these covers (`build/fin_screens/cover_rec.bin` beside the files of docs/coverage.md): never compared 162 -> **87**, held by a comment only 11 -> **0**.
Closed by real calls: Cranky's greeting $80EC5A-$80EC81 and the wrap $80ECAC, Candy's sentence $80F083-$80F09E, Funky's sentences $80F4F6-$80F53D (all three branches), the bend
$80D279-$80D29A, the other team's place $80E386-$80E3AC, $80EDE1-$80EDEA, the 27th song $80F96D. The 87 that remain:
- 28: the `wai` and the `bra` behind it of 14 frames ($80C0D4, $80CEDD, $80DB35, $80DF2E, $80E128, $80E8BE, $80EA54, $80EF8A, $80F225, $80F2FF, $80F3D1, $80F6B6, $80FB8C, $80FC8A): the
  runtime's by design, a C frame returns there.
- 46 in cranky_screen ($80EB5B-$80EB5C, $80EB7C-$80EBED, $80EC00-$80EC14): Cranky's last words, which only the end of a whole game in a contest reaches. Read, not run. OWED: a recording.
- 5 in language_frame and game_choice_frame ($80FACC, $80FC44-$80FC49, $80FC5C): the choice of the language, which no button reaches (docs/screens.md, "Never used"). Read, not run.
- 8: flicker_lights $80B7F4, $80B808; logo_frame $80BE79, $80BEA7; intro_frame $80CDAF, $80CDC2, $80CDE1; find_free_actor $80E66D: limits that no play met. Read, not run.

**A fault of the check itself** (for the lead; docs/TRAPS.md has no line yet): with `REC=` a run of `tools/ccheck.py` that also invents calls can change the play, and then says NODATA for what the
recording no longer reaches, with 0 FAIL. Two cases seen: (1) the files frames_houses, frames_map and screens_draw with run_actors checked together count one logic frame more in the frame
that leaves the map (logic frame 1365 of houses.rec; each file alone, and pairs, do not), so every later button comes one frame late; (2) with a level in the recording's head, invented calls of
map_frame use up the test's change of level at $8082AF, and the play enters another level. Until it is repaired: `--fuzz 0 --force 0 --seconds 0` for recordings (real calls only), and look at
the count of calls.

## Reads of the hardware whose moment counts (described only; the decision is the lead's and the user's)
C takes time for bus accesses only, so a read of a register that changes within a line happens earlier in C than in the original: $4212 about 756 master clocks. Which routines that touches:
- **`take_pads`** (c/kernel.c, `bit $4212` in a loop): bit 0 (the pads are being read) decides how often the loop turns, bit 6 (horizontal blank) lands in the overflow flag. Nothing tests that
  flag, but the NMI pushes it at the frame's `wai`: it shows in the stack page ($01FB), and for the five screens whose stack lies at $02FE in two sprites of one black frame. Callers: 13 frames
  through `screen_pads` (c/frames_*.c) and the level's frame. In every real call compared both moments lay outside the horizontal blank; an invented call can move the original's read into it
  (player_choice_frame, above).
- **The waits for the vertical blank** (`$4210` in a loop, c/frames.c and c/frames_kernel.c): the moment counts only within a few clocks of the blank's edge; no difference seen.
- `$4211` is read to acknowledge only, `$213F` asks for the console's kind: no moment in them.

In parity mode none of this C runs (the translated code does, with its own clock), so the question touches only the comparison of C with the original and the enhanced program's sameness.
Ways without charging time to C as a whole: (a) leave it, with the ASSUME that is there; (b) give the single read its place in the line: a number of master clocks per calling routine, taken
from the listing (the instructions between the frame's start and the read), added just before the read and taken back after, so that the read sees the original's beam; (c) have the check say
when the two moments lie on different sides of a blank's edge, instead of comparing the flag there: this reports, it hides nothing, but it is one comparison less at those calls and so needs the
user's word (hard rule 5). Recommended: (b) for `take_pads` only, since it is one read with 14 callers; nothing was built.

## Open
- Registers that are not followed, because they come out of another area's routine and no recording ends a frame there with a difference: Y and the overflow flag behind
  $BBA849 when the last object of the draw order that has a picture is drawn (they come out of the drawing itself), or when all 128 sprites are used; the other kind of
  sequence in $BCEFCA (first entry 0); the overflow flag behind the change of a contest's player ($B893B6: the sums of the banana count); a contest's game whose second slot
  fails in $B895A2; $B895E8 in a contest; begin_game()'s own leftovers; Y behind $80C27B when the common sounds are not loaded yet at a level's entry (they always are:
  the logo loads them).
- The houses and the flight are compared by real calls since the evening of 2026-12-25
  (above); Cranky's last words in a contest are not. The map was not walked further than the first world and, forced, the island (flight2).
- The chain against Mesen2's logs was not repeated after the repairs, and never run for the rooms.

Closed on 2026-12-25: the overflow flag behind the pads' read (the lead put the line into c/kernel.c, published 01:34). level_frame's 5 invented differences: the check moved
the high byte of RopesUsed ($1B29), and $80A7C8 then reads its list through the hardware registers; the wrapper now assumes RopesUsed even and below $10, with the reason
there (found by area objects).
player_choice_frame's one invented call that differed in v (it made `make test` red in `start`): the check had invented the chosen line ($116D) as $61xx. The frame
reads three tables through it; those reads then land in the slow registers at $4000, 18 master clocks more, and the frame's single read of $4212 falls into the
horizontal blank, whose bit `bit $4212` leaves in v. The line is 0-2 by the listing (the set-up clears it, the frame is its only writer): assumed in the wrapper,
with that reason. (The C reads $4212 about 756 master clocks earlier in the line than the original, because C takes time for bus accesses only; both lie outside the
horizontal blank in every real call.)
