# The window program (`dkc1`)
Code: pc/src/sdl_main.c (window, picture, sound, pace, battery memory, checkpoints, the scripted player of the tests), ui_menu.c (menu, start screen), ui_input.c (keys,
controllers), ui_draw.c and ui_font.c (drawing, own lettering), ui_states.c (state files), ui_files.c (files, ROM search, PNG), settings.c (dkc1.ini), savestate.c (the machine
as bytes), rewind.c. Taken over from ../dkc2 (same author), where docs/frontend.md describes the same program; what is written here was tried with this game.
Build: `make window pc PCB=build/frontend AREA=frontend`, linked by pc/window.mk against SDL2 (zlib licence, a shared library of the system). Check: `tools/check_window.py` (see "Checks").

    dkc1 [ROM] [--fullscreen] [--folder PATH]

For developers: `--enhanced` (the other timing model, pc/src/profile.h), and with it `NATIVE=1` (readable C in place of translated code, native.h). Without them it runs the
translated code with the original's timing: what `tools/pclockstep.py` compares with Mesen2.

## The player's files
In the system's usual folder (SDL_GetPrefPath; on Linux `~/.local/share/dkc1/`) or the one given with `--folder`:

| file | what |
|---|---|
| dkc1.sfc | copy of the ROM, made at the first start, checked at each start |
| dkc1.srm, .bak, .damaged | the battery memory (2048 bytes, as other emulators write it); how it was at the last start; one that was damaged |
| dkc1.ini | settings, plain text; comments, order and unknown lines stay |
| states/quick.state, slot-1 to slot-6.state, before-loading.state | saved states |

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
- Script actions added on 2026-12-24: `picture=<png>` (the game's picture that the next `shot=` is made of), `nomessage` (the note at the bottom goes away at once).

## Checks
`tools/check_window.py [names]` (38 tests; `--list`), `--native` the same with the readable C, `--program` another build. No test opens a window or makes a sound.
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

## Not built here
A stage editor, and every Enhanced feature: the user chooses those later. In the files taken over nothing of that kind is left: profile.h has one switch
(`CYCLE_TIMING`, the timing model, for developers and for `NATIVE=1`), the menu has no entry for it. Rewind and saved states are phase 12 and are in the menu.
