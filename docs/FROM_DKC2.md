# What this project has taken from DKC2 (../dkc2), file by file

Rule (docs/DECISIONS.md 9): a shared file is taken **as it is** from DKC2's published state (`../dkc2/build/good/pc/src`, tools from its tree).
What this game needs differently stands in `pc/src/game_port.h`, `game_front.c` and `game_none.c`. Where DKC2's file had its own game written in,
that part was moved behind `game_port.h` here and the change was written to DKC2 (`build/handoff/for_dkc2.md`, part "game_port.h"); until
DKC2 takes it, the file is listed as "changed". The next round is a diff: `diff ../dkc2/build/good/pc/src/<file> pc/src/<file>` must show only
what this table names. Round 1: 2026-12-25, DKC2's published state of 2026-12-25 12:05 (newest file).

"game names" below means, each time: `getenv("DKC2_X")` -> `getenv(GAME_ENV("X"))`, file names `dkc2.*` -> `GAME_FILE ".*"`, the window's and
the menu's title -> `GAME_NAME`, comments `DKC2_X` -> `<GAME>_X`. Nothing else is meant by it.

## pc/src

| file | DKC2's version | here |
|---|---|---|
| early.c, early.h | 12-25 01:33 | as it is (new here: less button delay) |
| ui_input.c | 12-24 18:59 | as it is |
| ui_draw.c, ui_font.c | 12-24 01:04 | as it is |
| rewind.c, rewind.h | 12-24 18:59 | as it is |
| video.h | 12-24 18:59 | as it is |
| video_beam.c | 12-25 01:33 | as it is (no sprite limit; the hooks of the wide view call game_none.c) |
| video_beam.h, ppu.c | 12-23 23:51 | as it is |
| video_pixel.h | 12-25 01:33 | as it is (new here) |
| video_stats.c | 12-24 01:24 | as it is |
| video_wide.h | 12-25 01:33 | as it is, the interface only: video_beam.c, early.c and the front end include it. Its functions are stubs in game_none.c: the wide view is not in this game yet |
| assets.h | 12-25 00:30 | as it is, the interface only: sdl_main.c includes it. The functions are in assets.c since round 4 |
| assets_files.c, assets_files.h | 12-25 00:30 | as it is: the front end's file functions (whole files, folders) live there |
| sdl_main.c | 12-25 01:33 | changed: game names; the ROM's size, SHA-1 and what is wrong with another file (GAME_ROM_SIZE, GAME_ROM_SHA1, game_rom_trouble); memory in the trace lines (GAME_AT_*); the test level (game_test_level); the volumes (GAME_VOLUMES) and asset files (GAME_ASSETS) only where a game has them; **parity**: no sprite limit, fast forward, saving by itself and "go on" are off with --parity (DKC2 gates only less button delay and the wide view); **ours carried in**: see "What this project had and kept" |
| settings.c, settings.h | 12-25 01:33 | changed: game names; the rows wide_view, music_volume, effects_volume, rumble and the action "retry" exist only if GAME_WIDE, GAME_VOLUMES, GAME_RUMBLE, GAME_RETRY (all 0 here: no line in the file, no row in the menu, no key) |
| ui_api.h | 12-25 01:33 | changed: includes game_port.h; the WHERE_ values moved there |
| ui_menu.c | 12-25 01:33 | changed: game names; the rows and help lines of the features above only where the game has them; the text about the ROM and the edition from game_port.h (GAME_EDITION, GAME_ABOUT) |
| ui_extra.c | 12-25 01:33 | changed: game names; where the game is, whether a level begins, its number, whether the picture is bright: game_where, game_level_starts, game_level_id, game_picture_bright instead of DKC2's addresses; the log line "autosave: level N, ok" without DKC2's "kind" |
| ui_play.c | 12-24 18:59 | changed: taken because fast forward's sound (play_fast) and the level's start for saving are in it; rumble asks game_rumble() (GAME_RUMBLE 0: never), retry exists only if GAME_RETRY (0) |
| ui_files.c | 12-24 18:59 | changed: game names only |
| ui_states.c | 12-24 18:59 | changed: game names; ours carried in: `<GAME>_STATE_BATTERY` (a test's switch: the battery memory comes from the state) |
| profile.c, profile.h | 12-24 18:59 | changed: game names only |

Not taken, and why:

| file | DKC2's version | |
|---|---|---|
| savestate.c, savestate.h | 12-25 01:33, 12-24 01:04 | **ours kept**: the format is the board's MERGED job. Added only: MAGIC from game_port.h, `wide_restart()` after a load (a stub here) |
| bus.c, timing.c, native.c, run.c, cpu.h, snes.h, apu_glue.c, pc/3rd/lakesnes | | the runtime and the sound are other pieces (MERGED jobs). timing.c and bus.c got the calls early.c needs, nothing else (docs/frontend.md, "Less button delay") |
| main.c | 12-25 01:33 | ours; taken into it: the switches of tools/check_early.py (EARLY, MEMORY, PICTURES, COST, PRESS, QUIET, ALL_SPRITES) |
| video_wide.c, video_wide_in.h, video_wide_map.c, video_wide_things.c, main_wide.c, main_wide.h | 12-25 01:33 | the wide view: a later piece |
| assets.c, assets_*.c, assets_colours.h, assets_forms.h, assets_table.h | 12-25 00:30 to 12:05 | asset files: a later piece |
| sdl_pace.c, sdl_log.c, sdl_wait.c, ui_log.h; ui_files.c with the move out of the system's folder | not published on 12-25 12:05 | **waits for DKC2's publish**: frame pacing by the display's rate, the timing log, the precise wait, the player's files beside the program moved from the system's folder |

## tools

| file | DKC2's version | here |
|---|---|---|
| tools/check_early.py | 12-25 00:44 | changed: one block at the top (GAME, KINDS, LEVELS, LEVEL_FROM, WHERE, AT) holds this game's levels, ticks and frame routines; the rest is DKC2's text |
| tools/check_window.py | 12-25 13:42 | merged into ours: taken and adapted (levels, ticks, where the game is): less_delay, screenshot, tv_look, autosave, autosave_killed, go_on, freeze, controllers, screen_saver, window_place, new_keys, all_together, older_program, fast_forward, all_sprites, play_together; `--old`, `<GAME>_NEW`. Not taken: wide_view, tall_window, retry, rumble, volumes (not in this game yet); timing_log, frame_pacing, files_fresh, files_moved, files_both, files_closed, files_move_killed (wait for DKC2's publish). Ours that DKC2 lacks, kept: states_recordings, rewind_recordings, picture_shown, sound_heard, frame_time, state_globals; new here: where_is, parity_off |
| pc/window.mk | 12-24 18:59 | ours, equal but for DKC2's `windows` target: here packaging/build.sh --windows does that |

## What this project had and kept (carried into the taken files)

| what | where | evidence |
|---|---|---|
| recordings in the window program (`<GAME>_REPLAY`: buttons, battery, level of tools/pclockstep.py's recordings) | sdl_main.c | check_window.py states_recordings, rewind_recordings |
| the picture as the window shows it (`picture=FILE`) | sdl_main.c | check_window.py picture_shown |
| the sound as the sound card gets it (`<GAME>_SOUND_DUMP`) | sdl_main.c | check_window.py sound_heard |
| computing time of each frame (`<GAME>_TIMES`) | sdl_main.c | check_window.py frame_time |
| the names of the state's fields in the log; every variable of the machine is a field or has a reason | sdl_main.c, savestate.c | check_window.py state_globals (it found the 16 variables that came with DKC2's files) |
| the wait in the background does not count as lateness | sdl_main.c (DKC2 has the same repair by now) | check_window.py background |
| two black pictures before the game's clock starts | sdl_main.c | check_window.py pace |
| savestate: version, the sound part, "go on" | savestate.c (ours) | check_window.py older_state, state_complete, damaged_states |

## Round 2: 2026-12-25, DKC2's published state of 12-25 15:31 (pc/src; its runtime files 15:39 are not ours to take)

What changed in `../dkc2/build/good/pc/src` between the state of 12:05 (round 1) and this one, and what was done with it here. DKC2 published frame pacing, the timing log, the precise
wait and the move of the player's files; parts of its taller view came with the same files and are behind `GAME_WIDE` here. A file not named below is as in round 1.

| file | DKC2's version | here |
|---|---|---|
| sdl_pace.c | 12-25 15:31, new | changed: game names only (`<GAME>_DISPLAY_MODES`) |
| sdl_wait.c | 12-25 15:31, new | as it is |
| sdl_log.c | 12-25 15:31, new | changed: a comment's file name only |
| ui_log.h | 12-25 15:31, new | changed: DKC2 had begun its own two names here, `LOG_FILE` and `TEST_(name)`; they are kept and now come from game_port.h (`GAME_FILE "-log"`, `GAME_ENV(name)`) |
| sdl_main.c | 12-25 15:31 (175 lines changed) | merged into round 1's copy (7 places by hand: the comment of the switches, the resampler's step with pace_speed(), the calls of the timing log beside our `<GAME>_TIMES`, the background wait, the actions' list, the switches read at the start). New game names behind game_port.h: `<GAME>_DISPLAY_HZ`, `<GAME>_DISPLAY_LOOSE`; the level's number in the timing log's place: `game_level_id()` instead of $D3. Ours: `<GAME>_TIMES` now uses work_ms() of sdl_wait.c instead of clock() |
| ui_files.c | 12-25 15:31 (187 lines changed) | merged: the one-time move from the system's folder. Game names: `GAME_FILE` for dkc2.ini, .srm, .srm.bak, the folder `<game>-moving`; `<GAME>_MOVE_STOP`, `<GAME>_MOVE_FULL` |
| settings.c, settings.h | 12-25 15:31 | merged: the new rows frame_pacing, fullscreen_rate, timing_log, steady_pictures as they are; the wide view's new text stays inside `#if GAME_WIDE`; `GAME_FILE "-log.txt"` in the help text |
| ui_api.h, ui_extra.c, ui_menu.c | 12-25 15:31 | merged without a conflict; round 1's changes stay |
| video_beam.c | 12-25 15:31 | as it is (the counters of the taller view: calls of video_wide.h) |
| video_wide.h | 12-25 15:31 | as it is, the interface only; game_none.c got stubs for the new functions (wide_set_view, wide_fixed_lands, wide_fixed_pixels, wide_x, wide_y) |
| apu_glue.c, main.c, main_wide.c, timing.c | 12-25 15:39 | not taken: runtime and the wide view |
| assets_*.c, assets_colours.h, assets_forms.h, assets_table.h, video_wide.c, video_wide_in.h, video_wide_things.c | 12-25 15:31 | not taken: asset files and the wide view, later pieces |
| tools/check_window.py | 12-25 13:42 (unchanged) | taken and adapted in addition: timing_log, frame_pacing, files_fresh, files_moved, files_both, files_closed, files_move_killed (no asset files here: the ROM's copy is one of the files that move; the move has 29 steps, each is tried) |

What each of the user's findings on real Windows is answered by (none of it was tried on a real display here):

| finding (board 13:10, 13:13) | file | how |
|---|---|---|
| pictures come late | sdl_wait.c | sleeps until shortly before the time and stays awake for the rest; Windows' exact timer where there is one |
| a stall of 470 ms | sdl_wait.c (`warm`), sdl_log.c | probably the program being read from the disk piece by piece: a thread reads all of it once after the start (DKC2: "not shown"). The timing log names such a picture and where the time went |
| the 165 Hz display | sdl_pace.c | the display sets the pace only when its rate divided by 1 to 4 is within 1 % of the console's; at 165 (and 144, 75) the console's clock does, and fullscreen asks the display for a fitting mode (120) |
| `clock()` is the wall clock on Windows | sdl_wait.c `work_ms()` | used by the timing log, the note of a sound gap and now by our `<GAME>_TIMES` |
| saves in the system's folder | ui_files.c | the files move beside the program once, whole, and a kill at any step leaves the old set or the new one whole |

## Round 3: 2026-12-25, the sound (the board's MERGED line of 15:39: the sound chip of all three projects)

| file | DKC2's version | here |
|---|---|---|
| pc/3rd/lakesnes/dsp.c, dsp.h, README.md | 12-24 18:59 | as it is, in place of this project's own rewrite |
| pc/3rd/lakesnes/apu.c, apu.h | 12-24 14:45 | as it is |
| apu_glue.c | 12-25 15:39 | changed: the game's part, the address of the sound program's flags, comes from game_port.h (`GAME_SPC_EFFECT_FLAGS`); two comments |
| timing.c | 12-25 15:39 | ours; taken into it: the second catch-up of the sound CPU (`apu_sync_due`, `unit_end()` with its calls) |
| savestate.c | 12-25 01:33 | ours; taken into it: the field `apu_sync_due`, `dsp_stateValid()`; VERSION 4. Not taken: DKC2's conversion of its own version 2 |
| main.c | 12-25 15:39 | ours; taken into it: `APU_POKE` (constructed cases); new here: the look at line 0 besides the one at line 225 (`APU0`) |
| tools/lua/apu_log.lua, tools/pclockstep.py | 12-25 15:39 | ours; taken into them: `APU_POKE`; new here: both moments are compared and decide |

Volumes, retry and rumble (the same evening): the front end's parts had come with round 1 and were switched on in game_port.h (`GAME_VOLUMES`, `GAME_RETRY`, `GAME_RUMBLE`: where the table of round 1 says 0, that was then).

| file | DKC2's version | here |
|---|---|---|
| ui_play.c | 12-24 18:59 | the log line of a rumble names the players and the strength |
| sdl_main.c | 12-25 15:31 | with `--parity` both volumes are 1 and nothing rumbles; a recording's LEVEL is not used up by the copy of "less button delay" |
| game_front.c | - | `game_rumble()`: new, for this game's memory; the list of events is DKC2's with barrel, boss and shaking ground added |
| tools/check_window.py | 12-25 13:42 | taken: `volumes`, `retry`, `rumble`; changed: levels, ticks, this driver's eight bytes that are never 0 ($0602), the look 120 instead of 90 pictures after an effect with 16 instead of 8 (this game's echo needs longer; numbers in the test); `rumble` with counted recordings |

## Round 4: 2026-12-25, the first start from the ROM and the packages

| file | DKC2's version | here |
|---|---|---|
| assets.c | 12-25 02:25 | changed: game names; files without a sum of their own in the table are allowed, and the SHA-1 of the whole is compared at each start (docs/assets.md) |
| assets_png.c | 12-24 23:58 | as it is |
| assets_forms.c, assets_forms.h | 12-25 12:05 | changed: only samples and colours; the rest is DKC2's forms for its own data |
| assets_files.c, assets_files.h, assets.h | 12-24 23:58 | as they are (round 1) |
| game_assets.c | none | new here: which form a file of this game has. DKC2 has that inside assets_forms.c |
| main.c | 12-25 15:32 | ours; taken into it: a folder in place of the ROM, `--import`; new here: `--image`, a copier's header taken off |
| tools/check_window.py | 12-25 18:28 | ours; taken into it: first_start with damaged files, killed and disk_full with asset files, files_* with the folder |
| packaging/linux/build_sdl2.sh, old_glibc.c, sdl_config.sh, public_names.txt | 12-24 19:10-19:29 | as they are |
| packaging/make_packages.py | 12-24 20:05 | changed: the leak check instead of rom_check alone; licences asked for by name; starts the exe on Windows itself where there is one; second start in another folder without the ROM |
| packaging/audit.py | 12-24 20:38 | changed: looks through leak_check.py; NAME; tables in nested braces; `--git` for a working copy |
| packaging/README-players.txt | 12-24 20:37 | changed: this game; blocks that depend on GAME_ features |

Not taken: assets_pictures.c, assets_tiles.c, assets_packed.c, assets_text.c, assets_scripts.c, assets_colours.h (more readable forms; nothing needs them), assets_watch.c (its finder), linux/cc_sanitize.sh.
From **DKC3**: `after_blank` in packaging/rom_check.py (tools/package_check.py). New here and not in the sisters: tools/asset_files.py, tools/check_start.py, packaging/leak_check.py.
