# The window program (`dkc1`)
Code: pc/src/sdl_main.c (window, picture, sound, pace, battery memory, checkpoints, the scripted player of the tests), ui_menu.c (menu, start screen), ui_input.c (keys,
controllers), ui_draw.c and ui_font.c (drawing, own lettering), ui_states.c (state files), ui_files.c (files, ROM search, PNG), settings.c (dkc1.ini), savestate.c (the machine
as bytes), rewind.c, ui_extra.c (screenshots, TV looks, saving by itself, the window's place, screen saver), ui_play.c (fast forward's sound), early.c (less button delay).
**Shared with ../dkc2** (same author): docs/FROM_DKC2.md lists each file with DKC2's date and whether it is taken as it is. What is this game's own stands in three files:
`game_port.h` (the interface), `game_front.c` (the ROM, where the game is, the test level), `game_none.c` (stubs for what this game does not have yet: wide view), `game_assets.c` (the forms of the asset files).
What is written here was tried with this game.
Build: `make window pc PCB=build/frontend AREA=frontend`, linked by pc/window.mk against SDL2 (zlib licence, a shared library of the system). Check: `tools/check_window.py` (see "Checks").

    dkc1 [ROM] [--fullscreen] [--folder PATH]

For developers: `--enhanced` (the other timing model, pc/src/profile.h), and with it `NATIVE=1` (readable C in place of translated code, native.h). Without them it runs the
translated code with the original's timing: what `tools/pclockstep.py` compares with Mesen2.

## The player's files
Beside the program, if that folder can be written and the system's usual folder (SDL_GetPrefPath; on Linux `~/.local/share/dkc1/`) holds nothing yet; else in the usual
folder; or where `--folder` says (DKC2's rule as published on 12-24; files already in the usual folder stay there: the one-time move waits for DKC2's publish):

| file | what |
|---|---|
| assets/ | the game's data, taken out of the ROM at the first start, checked at each start (docs/assets.md, "The asset files"); no copy of the ROM is kept |
| dkc1.srm, .bak, .damaged | the battery memory (2048 bytes, as other emulators write it); how it was at the last start; one that was damaged |
| dkc1.ini | settings, plain text; comments, order and unknown lines stay |
| states/quick.state, slot-1 to slot-6.state, before-loading.state | saved states |
| states/level-1.state to level-3.state, when-you-quit.state | saved by itself: the last three levels' starts, the moment the program was closed |
| screenshots/dkc1-0001.png ... | F12 |
| gamecontrollerdb.txt | optional, the player's own: mappings for controllers SDL does not know (also read beside the program) |

Each is written under a new name (`.new`), flushed to the disk, then renamed. A program killed at any moment leaves the old file or the new one.

## The ROM
Path as argument, else the copy, else any .sfc/.smc of 4 MiB beside the program, else the start screen (file dialog, or drop it on the window). Wanted: USA, version 1.2
(Rev 2), SHA-1 cd606e77ab2034438e06891cd2d067dad69b4d1a (docs/ROM.md); a copier's 512 bytes in front are taken off. Anything else is refused with a sentence that says what
it seems to be: a packed archive, another size, another game (the title at $FFC0), another edition (region $FFD9, version $FFDB), or this edition with bytes changed.
The cartridge's check of its battery memory ($80E964, docs/ROM.md) is the machine's business (pc/src/bus.c mirrors the 2 KiB), not the window's.

## Time and sound
- The pace is the console's, 60.0988 pictures a second by the computer's clock. With vsync a display that is too slow loses pictures; the game does not slow down.
- Sound: 32040 Hz from the sound chip, resampled with a cubic curve. The amount waiting in the device is held steady by making up to 0.9 % more or less, because no sound
  card's clock is exactly ours.
- In the background the game stops (can be switched off).

## Checkpoints
States, rewinding, the menu and reset happen only at the `wai` that ends a frame of logic (`checkpoint_hook`, timing.c; the 17 places of build/logic_done.json). In the
original's timing that lies in the middle of a picture, so the first picture after a load is only half there and is not shown. Where the game loads, there is no checkpoint:
from the first start, pictures 505 to 689 ("Nintendo presents" stands while the gramophone scene is loaded) have none, a level takes about 100 to 200. A key pressed then
acts at the end of the loading.

## Saved states
File: 12 bytes "DKC1 state\r\n", version, CRC-32 of the rest, size, time, small picture 128 x 112 RGB, then the machine (savestate.c: a table of fields with fixed widths,
little-endian, the sound CPU behind them). Checked before anything is touched: magic, version, size, checksum, then the values the program would use as an index or a time.
`state_unlisted()` looks for members of the console's memory that the table lacks.
- **Loading never changes the battery memory.** It belongs to the player, not to the moment; an old state cannot bring back an old save.
- Loading puts the present moment into "Before loading" first.
- `game_go_on()` (savestate.c, by the lead) is not a state: it lets the readable C leave a routine that the game never returns from. It was not changed.

## Rewind
Hold R or the left trigger. The newest state is kept whole, each older one as its difference to the next, with every pad read between the two, up to 64 MiB. A step back
loads the state two checkpoints before the wanted one and runs up to it with the recorded buttons, so that the picture is whole. On arrival the machine is compared with the
history (`rewind_wrong`, must stay 0). If a replay needs more pad reads than were recorded, it is given up and the player has the game back as it stands.
The battery memory is not rewound. Across a level's loading a step takes longer, because the loading is run again.

## Two players
Port 2 has a pad (`snes_pad2`) while a second controller is connected or player 2 has a key. It is not part of a state; it is set again at each pad read. "Swap the
controllers" gives a single controller to player 2. The game's own words for the pads are $0500 (player 1) and $0502 (player 2), new presses $0504 and $0506 (docs/kernel.md).

## For tests
Environment variables, read by sdl_main.c; none of them is a player's setting. `DKC1_ACTIONS="tick:action,..."` is a scripted player (`script_action` lists the actions; a
tick is one picture shown), `DKC1_LOG` prints what the player is told, `DKC1_TRACE` a line for each checkpoint (CRC of the state without the battery memory), picture and
piece of sound, `DKC1_FAST` does not wait, `DKC1_RANDOM=seed` presses buttons that depend only on the frame's number, `DKC1_TIMES` prints each frame's computing time.
- `DKC1_LEVEL=n`: at $8082AF, where the number of the level to load is final, level $16 (the one a new game loads) is replaced by n. The rule reads the game's memory
  alone, so a moment played again after rewinding, or loaded in another process, goes the same way. It also replaces $16 when it is loaded later.
- `DKC1_REPLAY=file`: a recording of `tools/pclockstep.py` (build/lockstep/*.replay), played as pc/src/main.c plays it: a pad value for each read of $4218, the bytes its
  steps wrote after a logic frame, the first level, the battery memory at the start. Where the play stands is noted for each checkpoint beside the master clock, so that
  rewinding finds it again; a state saved by the script has it in a file beside it (`replay-<slot>.at`).
- `DKC1_STATE_BATTERY`: loading takes the battery memory out of the state. Only so does a recording in which the game saves go on as it went.

- `DKC1_SOUND_DUMP=file`: what the resampler was given and what it made, and each piece sent to the device (test `sound_heard`).
- Script actions added on 2026-12-24: `picture=<png>` (the game's picture that the next `shot=` is made of). `hush` (DKC2's name; ours was `nomessage`): the note at the bottom goes away at once.
- With DKC2's files came: `DKC1_NEW=1` (does not ask whether to go on with the last game), `DKC1_SCREENS=WxH+X+Y,...` (invented screens), `DKC1_SOUND_CLOCK=n` (an imagined sound card, n millionths
  fast), the actions `where`, `realtime`, `move=`, `maximize`, `level=`, `battery=`, `axis=`, `focus-`. The CHECK line of `DKC1_TRACE` ends in `where N` (game_where()).
- pc/src/main.c (headless) for `tools/check_early.py`: `EARLY=1|2`, `ALL_SPRITES=1` (both ignored with --parity), `PICTURES`, `MEMORY`, `COST`, `PRESS=reading:buttons`, `QUIET=reading`.

## This game's part: game_port.h
The shared files ask the game only through `pc/src/game_port.h`. For DKC1 (`game_front.c`; every address is from our listing and documents, bank $7E):

| question | answer | from |
|---|---|---|
| where is the game (`game_where`) | $1C (FrameRoutine) = $80A9 and $0508 (StepRoutine) = $9723: a level; $80A9 with another step: between (it loads or ends); $E677 map, $EE54 Cranky, $F592 Funky, $F0F3 Candy: the map; $F848 (choice of game) with $057D & $0020: the map (Candy saves); else no game | docs/kernel.md, docs/screens.md |
| does a level begin (`game_level_starts`) | always, when asked: the front end asks at the first checkpoint in a level after the map or no game; rooms and bonus rooms are entered from inside a level | measured, below |
| is the picture bright (`game_picture_bright`) | $051A = $0F | docs/kernel.md |
| which level (`game_level_id`) | $3E, and whose turn ($44) when $42 = 2 | docs/screens.md |
| the test level (`game_test_level`) | at $8082AF level $16 is replaced | docs/kernel.md |
| the ROM | 4 MiB, the SHA-1, title and version at $FFC0, $FFD9, $FFDB | docs/ROM.md |

Measured with `check_window.py where_is` (every checkpoint of the recordings attract, bonus, cranky, funky, candy): 12 frame routines, each with the place above; in "bonus" the order is map,
between, level $16, between, room 2, between, level $16, map, and only the level is saved by itself. Seen besides (build/scratch/cascade1/survey*.txt): game over and two players in turns
go through the map; the ending's recording runs under the map's routine $E677, so closing the window there keeps the moment (harmless, not tried by a person).
This game's demonstration shows no level: the titles are never "a game".

`GAME_WIDE` is 0: **not in this game yet**. Then the setting is not in dkc1.ini, the row not in the menu. `GAME_VOLUMES`, `GAME_RETRY`, `GAME_RUMBLE` are 1 since 2026-12-25 (below; the volumes: docs/sound.md, "Two volumes").

## Parity mode
`--parity` is the original as it is. There every comfort is off whatever dkc1.ini says: less button delay, no sprite limit, fast forward, saving by itself, the offer to go on, retry, rumble and the two volumes (sdl_main.c: each
asks `profile_parity`). `check_window.py parity_off`: with all of them on and the fast key held, memory, pictures and sound of each frame are those of `--parity` with all off; nothing is saved.
The player's settings are not changed by it. (Screenshots, the looks, freezing, rewinding and states do not change what the game does and stay.)

## Saving by itself
Switch "Save by itself" under Game, normally on. All of it is under Load state and never touches the battery memory.
- **At the start of each level**, the last three: the first checkpoint in a level after the map or a screen without a game, when the picture is bright (at most 240 frames of logic later).
  The same level again replaces its first try. Rooms and bonus rooms entered from a level are not saved. The new file is written first, then the older ones move on by renaming.
- **When the program is closed in the middle of a game** (level, map, shops): "When you quit". While a level loads, the program first runs on unseen until the level is there.
  `stopped = on` in dkc1.ini makes the next start ask "Go on" or "Start from the title".
- Not a game: logos, intro, titles, the choices of game and players, the demonstration.

## Freeze, fast forward, screenshots, looks, window, controllers
- **Freeze**: P or Pause stops at the next checkpoint, N goes on by one frame of logic (in this game sometimes two pictures), P lets go. Silent meanwhile.
- **Fast forward**: while Tab or the right trigger is held, 2 to 10 times as fast (setting, normally 4). Every frame is calculated as always, one of so many is shown. Of the sound the first 50 ms of
  each stretch are played and blended. If the computer cannot do so many frames, the game runs as fast as it can: on the test computer under load 17, 10 times fails while the intro loads
  (3 to 4 ms a frame; one sound gap), not in a level. Nothing speeds up by itself.
- **No sprite limit** (Video, normally off): draws what the console drops past 32 sprites or 34 tiles on a line. In this game that shows only in few rooms (docs/video.md: 38, 82, 210);
  `all_sprites`: 53 of 7981 pictures of rooms 38 and 210 show more, the game's memory is the same.
- **Screenshot**: F12, the console's own pixels (256 or 512 x 224), into the player's folder `screenshots/`.
- **Looks**: Sharp, Whole steps, Smooth, Scanlines, CRT (the last two need a picture at least twice the console's height).
- **Window**: size, place, maximized, fullscreen are kept; the window never starts outside the screens. No screen saver while the game runs.
- **Controllers**: Select and Start held for half a second open the menu; a controller that goes away opens it, too; gamecontrollerdb.txt in the player's folder or beside the program.

## Less button delay
Setting `less_delay` (Game), normally on; code pc/src/early.c, taken as it is; ../dkc2/docs/frontend.md describes how it works. At line 224 the machine is copied, the copy runs through the
blank and one picture with the buttons it has, the machine is put back, and the copy's picture is shown: one picture sooner than the console. The copy is not heard, gets no new buttons and is
in no state. It needs these calls in the runtime (the lead's files): timing.c (line 224 and 225, the `wai`, the vertical blank, `timing_resume`), bus.c ($2100, the sound ports, $4218).
For this game, `tools/check_early.py` (numbers under Checks): memory and sound are equal at every blank; pictures are the console's next one except where the coming frame's logic changes
the picture while it is sent ("sending": most in room 104) and about ten blanks of each loading, where one DMA covers line 224 and no copy can be made (the picture stays).

## Frame pacing, timing log, the wait, the files' move (round 2 of docs/FROM_DKC2.md)
Taken from DKC2 as published on 12-25 15:31; ../dkc2/docs/frontend.md describes them. They answer what the user found on real Windows (the table is in docs/FROM_DKC2.md).
- **Frame pacing** (Video: "Frame pacing", normally "Match the display"; sdl_pace.c): with vsync, one frame of the game for each picture of a display whose rate divided by 1 to 4 is within 1 %
  of the console's 60.0988; then no picture is left out or shown twice, and the game runs at the display's pace (60.00 Hz: 0.16 % slower, the sound with it). At 75, 144 or 165 Hz, with an unknown
  rate or a vsync that does not wait, the console's clock sets the pace as before. "Display rate in fullscreen" asks the display for a fitting mode. Never with `--parity`.
- **The wait** (sdl_wait.c): sleeps until shortly before a picture's time and stays awake for the rest; on Windows the exact timer, and a thread that reads the program from the disk once.
- **Timing log** (Game: "Timing log", normally off; sdl_log.c, ui_log.h): `dkc1-log.txt` in the player's folder: the computer, the display, each picture that came late or was left out and
  where the time went, a summary every few seconds. It names no folder and no user. The log of the start before is kept as `dkc1-log-before.txt`.
- **The player's files** (ui_files.c): beside the program, whenever that folder can be written. Files of an earlier version in the system's usual folder move there once, whole: copied into
  `dkc1-moving`, compared, then renamed; a program killed at any step leaves the old set or the new one whole. Files in both places: those beside the program count, the others are left alone.
- `DKC1_TIMES` uses `work_ms()` (sdl_wait.c), the processor's time on Windows, too.

## Retry
F2, pressing the right stick, or "Retry the level" at the top of the menu: back to the first checkpoint of the level (pc/src/ui_play.c, from DKC2). It is a state in memory made there; everything of that moment comes back (lives, bananas, letters),
except the battery memory, which stays as it is now. It belongs to one attempt: not offered on the map, on the title, or in a state from another attempt or from before the program was started; it says so then. After a lost life the game always goes through
the map (seen in the recordings playgameover, six lives, and gameover), so the next try is a new attempt and the lost life stays lost. Until the map comes, also while the Kong falls, a retry brings the start back with the lives of then, as a saved state would. Bonus rooms belong to the attempt they were reached in. Rewinding leads across a retry back to the frames before it. The game never does it by itself, and nothing is written into a running game: no life is given or taken.

## Rumble
Setting "Rumble" (Game), off at first. After each frame of logic in a level `game_rumble()` (pc/src/game_front.c) looks at the game's memory and never writes there; ui_play.c passes it on.

| felt | strength %, ms | where the memory shows it |
|---|---|---|
| a life lost | 100, 500 | a Kong's state $0B, $3B, $4B, or at the hit already: state $11 with animation $10 |
| a Kong lost | 70, 300 | state $0D, in water $3A |
| thrown back | 60, 220 | state $0F |
| the animal lost to a hit | 60, 220 | $0512 + Kong becomes 0 and $16D1 + Kong (blinks) is set in the same frame; getting off does not blink |
| a boss hit | 50, 150 | the object of type $70: beaver animation $195, bee stage 3, bird stage 7 or 9, king stage 5 (docs/enemies2.md) |
| a barrel shoots | 45, 120 | state $29 or $47 to $28, $2A, $48, $49 |
| the ground shakes | 30, 45 or 60, 150 | $1B0B is set above what it was; its size gives the strength |
| a hard landing | 35, 100 | stands at least 176 pixels below the highest point since it last stood or rose (176 is chosen, as in DKC2; not in water) |

The strongest of a frame is felt. A team: both pads; a contest: the pad of whoever's turn it is ($44). The drum boss cannot be hit; its falls are felt as shaking ground. In the last fight the ground shakes about a hundred times (cannonballs): whether that is too much a person has to say.
The counts of the test `rumble` are not the program's own: they were taken apart from it from the memory that dkc1_headless prints (`PEEK`), in twelve recordings.

## Checks
`tools/check_window.py [names]` (63 tests; `--list`; `--old PROGRAM` for all_together and older_program), `--native` the same with the readable C, `--program` another build. No test opens a window or makes a sound.
The short form for `make test`, about seven minutes, exit status 1 on a fault:

    python3 tools/check_window.py --short

It runs first start, settings, battery, states (title, one recording, damaged files), the two tests of the table of the state, widths, the window's picture, rewind, the sound sent to the device,
the comparison with the headless program, and then `tools/check_video.py --scenes title,room:1` (Mesen2's pictures are kept in build/video_ref; without them Mesen runs for a minute). Nothing in it
measures time: `pace`, `sound` and `frame_time` need a quiet computer and are run by name.

Results of 2026-12-24 (program of 21:30 and later, the runtime published at 21:28:53; the machine's load was 17 to 39 all evening):

| what | command | result as printed |
|---|---|---|
| pace | `check_window.py pace` (load 26.5 before, 24.8 after) | ok: vsync off: 60.0989 a second, much too late 0 times; vsync on: 60.0989 a second, much too late 0 times |
| sound without gaps | `check_window.py sound` (load 24.8, 23.1) | ok: clock +0: 0 gaps, 1261 of 1280 waiting; clock +3000: 0 gaps, 1246 of 1280 waiting; clock -3000: 0 gaps, 1283 of 1280 waiting |
| time of a frame | `check_window.py frame_time`, three times (load 22-26, 24-39, 19-28) | FAILED each time, **not proved at that load**: slowest frames 9.5 to 12.0 ms where the test wants 8.3 (half a frame), all while the game loads ($BC9E) or in a shop; mean 3.8 to 4.9 ms, of which the window 2.4 to 3.0 (SDL's software renderer). The first try found a fault, see below |
| short form | `check_window.py --short` | check_window: all passed; 232 pictures equal, 0 different |
| states in the 8 recordings | `check_window.py states_recordings` | ok, 4703 + 4391 frames of logic, 30 moments of which 28 with pads that change |
| the same and rewind with the readable C | `check_window.py --native states_title` / `states_recordings` / `rewind_recordings` | ok: 2421 frames; 6453 + 6445 frames; cranky 2931, candy 1620, funky 2967 frames again |
| readable C against translated code | `tools/replaycheck.py --exe build/frontend/dkc1_headless --jobs 1` | 61 of 61 recordings identical, 45476 fingerprints |
| sanitizers (address, undefined behaviour) | build/frontend-san: `make window PCB=build/frontend-san AREA=frontend PC_CC="gcc -fsanitize=address,undefined -fno-omit-frame-pointer"` with the translated code's objects copied in (not instrumented); `check_window.py --program build/frontend-san/dkc1` with first_start ini_by_hand older_state states_title widths damaged_states, states_recordings for all 8 recordings | all ok, no finding; later also settings_restart battery picture_shown rewind_same rewind_recordings sound_heard (short forms): ok. All with `ASAN_OPTIONS=detect_leaks=0`. One run of first_start with leaks looked for: 240 bytes in 3 pieces, allocated inside SDL below `SDL_RenderPresent` (the start screen's first picture), not freed when the program ends; nothing of ours, nothing that grows |

The fault `frame_time` found: the first two pictures cost the window 12 to 27 ms each (textures, the lettering, the renderer's first use). `main()` now draws two black pictures before the game's clock
starts; the first picture takes 4.4 to 6.9 ms since, and the test holds it against the same 8.3 ms as all others.

Tests added on 2026-12-24: `picture_shown` (every pixel of the window is the game's picture, 512 and 256 wide, enlarged by whole numbers), `sound_heard` (every sample sent to the device lies on the cubic
curve through the console's samples, computed again in the test; each piece sent is the resampler's times the volume), `state_globals` (below). `states_recordings` now saves six moments in each
recording, 220 ticks apart, three of them shortly before the pads change, and plays on first from those after which the pads really change.

### Planted faults
Each in a copy (build/frontend/faults/<name>/, made by build/scratch/frontend/fault.sh), never in the tree. "Found" is the test's FAILED.

| fault | test | found |
|---|---|---|
| a member of the console missing in the state (`snes.hofs`) | state_complete | yes; states_title does not see it (the game writes the scroll registers every frame) |
| the place in the recording not restored after rewinding | rewind_recordings | yes: cranky: frame 449 is another one the second time |
| the place in the recording one read off after loading a state | states_recordings | **no** with the moments it had (cranky 3901-4785: the pads do not change there). Test repaired, see above; then yes: saved at 663: memory: frame 689 differs |
| the window's picture one pixel to the right | picture_shown (new: no test compared the window with the picture) | yes: 15432 pixels of the window are not the game's |
| a layer of the picture one pixel off (video_beam.c) | check_video.py title,room:1 | yes: 77 pictures equal, 155 different |
| 60.0 pictures a second | pace | yes: 59.9997 a second |
| a state file's checksum not looked at | damaged_states | yes: 2 of 7 refused |
| loading a state brings its battery memory along | older_state | yes; `battery` does not see it |
| the two sides of the sound swapped in the resampler | sound_heard (new: nothing looked at what goes to the device) | yes: 540890 of 2177116 samples are not on the curve |
| rewinding plays on without button B | rewind_same | yes: frame 1998 is another one the second time. A first fault of this kind (two pad values that differ only in A, X, L, R taken for one) was not found: random pads hardly ever differ in those alone |

The table of the state (savestate.c) has 17 fields that lie outside the structures `Cpu` and `Snes`, where `state_complete` cannot see them. Each was taken out once, against states_title:

| found | not found |
|---|---|
| mclk, beam_event, ppu_mosaic_counter, ev_kind, irq_step (the file is refused: `state_problem` reads them), frame_number (memory: frame 91 differs) | next_event, frame_target, irq_at, fastrom, nmi_count, nmi_lock, nmi_ready, hdma_pending, hdma_delay, irq_line, irq_ready |

Why the eleven are not seen, as far as read in timing.c and bus.c (probably; no test proves it): next_event is the earlier of beam_event and irq_at and is made again by the first event; frame_target is
used by the developers' timing model only; fastrom is written by the game at $808011 right after a reset and has the same value at every checkpoint (also not found by `as_headless`, which resets);
the NMI, IRQ and HDMA flags are at rest while the CPU sleeps in the `wai` where a state is taken; irq_at was also tried with states_play (levels 1, 10, 7): not found.
So these fields cost nothing and may never matter; taking them out is not proposed.
`state_globals` closes the other side: every variable of bus.c, timing.c, ppu.c, video_beam.c, apu_glue.c and run.c (`nm` of the objects beside the program: 68) must be a field of the table or
stand in the test's list NOT_STATE with its reason. A new variable in the runtime fails there until somebody decides, and so does a field taken out of the table: without `nmi_lock` it says
"neither in the state nor known as not needed there: timing.c: nmi_lock". So each of the eleven is found by this test, by its name.

### 2026-12-25: the front end shared with DKC2 (program build/cascade1, load 15 to 21)

| what | command | result as printed |
|---|---|---|
| less button delay | `check_window.py less_delay` | ok: 3027 pictures one blank sooner, 8 others |
| | `check_early.py same --levels 1,22,104 --seeds 1-2` | 6 of 6 runs ok; together: next 17518, sending 411, buttons 4, sound 0, kept 67, WRONG 0, blanks 18006, differ 0 |
| | `check_early.py press --levels 1,new` | 2 of 2 runs ok; together: -->- 17, 3->2 6, 2->1 13 (Start: third picture becomes second, other buttons second becomes first) |
| | `check_early.py cost --levels 1` (load 17) | without: mean 1530 microseconds a picture; with: mean 1719 |
| fast forward | `check_window.py fast_forward` | ok: 2614 frames of logic as without; 1400 pictures equal with less button delay; 2.01 times, 0 gaps; 4.01 times, 0 gaps; 10.03 times, 0 gaps |
| no sprite limit | `check_window.py all_sprites` | ok: 53 of 7981 pictures show more |
| screenshots, looks | `screenshot`, `tv_look` | ok: 3 of 3 are the picture shown, widths [512, 256, 256]; light of a line's four rows: 0.94, 1.00, 0.94, 0.54 |
| saving by itself | `autosave`, `autosave_killed`, `go_on` | ok: levels [7, 10, 224] kept; of the rooms ['22', '2', '22'] of a recording only the level; 36 steps; 412 frames of logic after going on as in the uninterrupted run; also while loading, frozen, from the menu, on the map |
| window, keys, controllers | `window_place`, `screen_saver`, `new_keys`, `controllers`, `freeze` | ok: 12 of 12 invented ones wholly on a screen; 2084 frames of logic as without |
| everything at once | `all_together`, `play_together`, `older_program` with `--old` (the program before this round) | ok: 3882 pictures one sooner, 5 not, 3 others; 3485 frames of logic, 3900 pictures, 3900 pieces of sound equal to the older program's; 8 of 8 states, 1490 frames of logic as in the older program |
| this game's part | `where_is` | ok: 12 frame routines, each with the place docs/screens.md gives it |
| parity | `parity_off` | ok: 3905 frames of logic, 4320 pictures, 4320 pieces of sound equal |
| the tests from before | the 33 others by name, then `pace sound frame_time` (load 17.6 to 14.9) | all ok after four tests took DKC2's repairs (rom_beside_program, settings_restart, menu_mouse, killed); pace 60.0989 a second; sound 0 gaps; frame_time: ok once (slowest 8.0 ms of the 8.3 allowed), then FAILED twice at load 2 to 6 (9.3 ms; round 2's program 9.0 ms): **not proved**; the program from before this work costs the same (mean 5.5 ms a frame measured the same way) |

Planted today (build/cascade1/faults/<name>, made by build/scratch/cascade1/fault.py from copies of the staged files); "found" is the test's FAILED:

| fault | test | found |
|---|---|---|
| fast forward: the key does nothing | fast_forward | yes: one in four is drawn while the key is held: 3030 of 3030 pictures |
| fast forward works with --parity | parity_off | yes: pictures differs: 4320 and 3320 lines |
| less button delay never on | less_delay | yes: 1163 of 2981 pictures are not the console's next one |
| less button delay works with --parity | less_delay, parity_off | yes, both: --parity: other pictures |
| the copy's writes reach the sound CPU (bus.c) | less_delay; check_early.py same | yes, both: SOUND, the first other one is number 35; memory and sound DIFFER in 4, 50 |
| saving by itself at every checkpoint | autosave | yes |
| saving by itself with --parity | parity_off | yes: all: something was saved |
| a loading level counts as the map (game_front.c) | autosave, where_is | yes, both: the bonus room is saved; frame routine $80A9 gives 2 |
| no sprite limit works with --parity | parity_off | yes: pictures differs, first at picture 3635 |

Found by the tests while adapting: `state_globals` named the 16 variables that came with DKC2's files (each has its reason now, early.c's, too); `freeze` counts frames of logic, because one
frame of this game's logic can take two pictures; `fast_forward`'s clock part needs buttons, because without them this game stays in its titles.

### 2026-12-25, round 2 (program build/cascade1/r2, load 2 to 9)

| what | command | result as printed |
|---|---|---|
| frame pacing | `check_window.py --jobs 1 frame_pacing` | ok: 59.94 Hz: the display, 1 for each frame; 60 Hz: the display, 1 for each frame; 75 Hz: the clock; 120 Hz: the display, 2 for each frame; 144 Hz: the clock; 165 Hz: the clock; 240 Hz: the display, 4 for each frame; 1835 frames of logic, 2241 pictures, 2250 pieces of sound equal with the display's pace and the console's |
| timing log | `timing_log` | ok: picture 960 kept for 70.16 ms and 6 late pictures noted; 5 summaries; 1785 frames of logic, 2191 pictures, 2200 pieces of sound equal with and without |
| the files' place | `files_fresh files_moved files_both files_closed files_move_killed` | ok: 5 files beside the program; 7 files and 5 folders moved; 29 steps; killed at 29 of them: 21 times the old set was whole, 8 times the new one; no room at 6 steps: all stays in the old place |
| round 1's features again | `state_globals parity_off less_delay all_sprites picture_shown autosave pace sound first_start rom_beside_program settings_restart` | all ok (18 settings; 100 variables) |
| frame_time | `frame_time` | FAILED, 8.8 and 9.0 ms; round 1's program in between: 9.3 ms. Not proved, not caused by this round |
| against Mesen2 | `pclockstep.py --scenario room:1,room:22,play:level1`; `check_video.py --scenes title,room:1` | 3 of 3 runs identical; 232 pictures equal, 0 different |
| Windows | build.sh --windows in a copy; `compare_builds.py <linux> <exe> playlevel22_1`; dkc1.exe offscreen in real time with the timing log | 2 of 2 plays identical in both builds; `360 memory: 9FEA4B89`, exit 0, the log says "the program waits with: Windows' high-resolution timer"; 2 sound gaps in those 6 seconds (SDL's dummy sound on Windows; not looked into) |
| planted: a 75 Hz display counts as fitting (sdl_pace.c) | frame_pacing | found: 75 Hz: The display sets the pace |
| planted: the files never move (ui_files.c) | files_moved | found: nothing about the move |

### 2026-12-25, evening: two volumes, retry, rumble (programs build/sound3/b4 and b6, load 8 to 25)

| what | command | result as printed |
|---|---|---|
| retry | `check_window.py retry` | ok: 822 frames after two retries as in the uninterrupted run, 204 after taking one back |
| rumble | `check_window.py rumble` (13 minutes) | ok: 239 times: Kong lost 3, animal lost 6, barrel 6, boss hit 32, ground shakes 131, hard landing 30, life lost 9, thrown back 22 |
| the two volumes | docs/sound.md, "Two volumes" | |
| --parity | `check_window.py parity_off`, with rumble on, both volumes low, F2 pressed | ok: 3910 frames of logic, 4325 pictures, 4325 pieces of sound equal |
| all comforts together | `check_window.py play_together --old <program before>` | ok: 3485 frames of logic equal to the older program's |
| planted: a retry loads the battery memory, too (ui_play.c) | retry | found: the battery memory changed |
| planted: rewinding does not know of the jump | retry | found: rewinding does not lead back |
| planted: a retry is offered in another attempt | retry | found: offered: 'Back' in place of 'The start of this' |
| planted: rumbles with the setting off; strength cut at 60 | rumble | found, both |
| planted: always player 1; king's stage 4; animal never; a life only at state $0B; a write into the game's memory (game_front.c) | rumble | found, all five; the last two only since the test compares the frames of the lives and the memory with --parity |
| planted: rumbles with --parity (sdl_main.c) | parity_off | not found by it: nothing the game or the player sees changes there without a pad. `rumble` finds it (its --parity run must not rumble) |

Mended on the way: a recording's LEVEL was used up by the copy of "less button delay" (hook_mode_change, sdl_main.c), so in the window program the recordings goal224, beat* and playlevel* had played level $16 instead of their own;
`states_recordings` with goal224 had therefore not tested that level before this day. tools/pclockstep.py was never concerned.

## What a person has to try
No test here has a display, a sound card or a controller: the window is SDL's `offscreen` driver, the sound its `dummy` driver, the pad a virtual one. Start with

    build/frontend/dkc1 baserom/game.sfc

(the first start copies the ROM into the player's folder; later `build/frontend/dkc1` alone; `--folder <path>` keeps the files somewhere else).

| try | look for |
|---|---|
| the window: drag its edge, the sizes under Video, fullscreen and back, the three kinds of scaling, both pixel shapes | a sharp picture of the right shape, no flicker when the size changes; "Nintendo presents" (512 wide) as sharp as the rest |
| a level that scrolls, for a minute, with "Avoid tearing" on and off | even movement. With it on, a 60.0 Hz display leaves out one picture about every 10 seconds: is that seen? No tearing with it on |
| the title's music for some minutes, then a level | no crackle, no gaps, no drift in pitch; the delay between a jump and its sound, with each of the three settings of the delay |
| the volume, and another window in front | quieter without distortion; the game stops in the background and the sound ends without a click |
| headphones or the sound device pulled out and put back while it plays | the sound comes back within a few seconds, the game goes on meanwhile |
| a controller: plugged in before the start, and while the game runs; pulled out in a level | buttons lie where they lie on the console's pad (by position, not by letter); Select with Start opens the menu; pulling it out says so |
| Controls: give a button another meaning, then "Back to normal"; a second controller for player 2 (team and contest) | the new button works at once and after a restart |
| F5, F7, and holding R (or the left trigger) in a level | the moment comes back with picture and music; rewinding looks even and can be held for a minute |
| a game saved at Candy's, the program closed, started again | the saved game is there |
| a key pressed while a level loads | it acts when the loading is over (there is no checkpoint during loading) |
| the program left running for an hour | no growing delay of the sound, the pace stays |
| "Less button delay" on and off in a level with many jumps | does the jump feel sooner with it; any flicker, a wrong picture for an instant, lines of the water in room 104 that tremble |
| Tab held in a level and on the map, at 4 and at 10 times | the sound stays a sound (no crackle), the game does not stumble when the key is let go |
| a level begun, the window closed, the program started again | "Welcome back": Go on is exactly there, music included; Load state shows the last three levels with their small pictures |
| F12 in a level, the looks Scanlines and CRT in a large window and fullscreen | the screenshot is the picture; the looks please or not |
| the window moved to a second screen, closed, started | it comes back where it was |
| "Music" and "Effects" under Sound: one at 0, then the other, in a level | only the other is heard; a tune with single notes missing where an effect would be is right (it takes the voice) |
| F2 and the right stick in a level, then holding R | the level's start at once with its music; rewinding leads back to before it |
| "Rumble" on with a real controller: a barrel, a hit, a long fall, a boss, a contest with two pads, the last boss | the strengths fit; the right pad shakes; the last fight is not too much |
| "No sprite limit" in room 38 or 210 | nothing looks wrong with it on |
| on Windows, a 60 Hz and the 165 Hz display, "Frame pacing" on both settings, a level that scrolls for some minutes | even movement, no picture that comes late; at 165 Hz in fullscreen the display goes to 120 |
| "Timing log" on, play until something stutters, then read dkc1-log.txt | the stutter has a line, and the line says where the time went; no folder or name in the file |
| a program folder with saves from before in the system's folder (Windows: AppData/Roaming/dkc1) | at the first start they are beside the program, the saved game is there, the old folder is gone |

## Not built here
A stage editor. Not in this game yet (later pieces of docs/DECISIONS.md 9): the wide view.
profile.h has one switch (`CYCLE_TIMING`, the timing model, for developers and for `NATIVE=1`), the menu has no entry for it.
