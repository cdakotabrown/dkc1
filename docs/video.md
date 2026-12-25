# The picture
Program: pc/src/ppu.c (HDMA, when a line is drawn), pc/src/video_beam.c (drawing), pc/src/video.h (the picture's layout, for the front ends), pc/src/video_stats.c (counts what is used).
Checks: tools/check_video.py with tools/lua/video.lua (pictures against Mesen2), tools/video_stats.py (the tables below). The code was taken over from ../dkc2 (same author); what is written
here was measured with this game on 2026-12-24.

## How it is drawn
The chip works on a line of 341 dots like this: the 256 pixels come out at dots 22-277; the tiles they are made of are fetched at dots 0-263; at the same time the sprites of the *next* line
are looked up in OAM (dots 0-255), and their tiles are fetched at dots 270-339. Each of these uses the registers as they are at that moment. Nothing is computed until a register is about to
change or the line is over: before any write to $2100-$213F (`ppu_before_write`, called by bus.c; HDMA does it itself, byte by byte) everything up to the present dot is done. The game's HDMA
writes at dots 282-303, when all pixels are out, so nearly every line is one piece.

- HDMA at the end of line L is seen from line L+1 on. The sprites of L+1 were looked up before it, and their tiles are being fetched while it runs.
- 32 sprites and 34 sprite tiles in a line; with too many tiles the lowest sprite numbers lose theirs. Both limits are reached by this game (below).
- A picture has 224 rows of 256 pixels, or of 512 if any of its lines was hi-res (mode 5); then the other rows are doubled. The game changes $2105 by HDMA in every picture, so pictures
  with lines of both widths exist ("Nintendo presents").
- Without the console's timing (the developers' `--enhanced`) a line is drawn in one piece after its HDMA; the CPU never writes during a picture there.
- Not modelled: interlace and overscan ($2133 is always 00 here). $213E (sprite limits exceeded) always reads as "no".
- The places and the order of the fetches, the limits and the arithmetic follow Mesen2, the reference of this project; nothing was compared with a console.

## What the game uses
`tools/video_stats.py --exe build/frontend/dkc1_headless --levels 1-229 --frames 2600 --jobs 1 --by-level`: all 229 rooms (random input leaning right, seed 1) and 10,400 frames of title and
demonstrations, 230 scenes, 120,628,100 lines not blank. Every run passes the logos and the title, so what those use is counted in all of them.

| register | what | values (scenes that had them, of 230) |
|---|---|---|
| $2100 | brightness, forced blank | every brightness 00-0F in all 230; by HDMA in the title's scenes (attract) |
| $2101 | sprite sizes, tiles | 00 (230) |
| $2103 | first sprite | 00 (230), 80 (230) |
| $2105 | mode | 00 (230, 690 lines), 01 (230), 03 (230), 05 (230), 07 (230), 09 (179) |
| $2106 | mosaic | 00 (230) |
| $2107 | map of layer 1 | 00, 59 (33), 69 (79), 6B (15), 6D (67), 70 (2: rooms 92, 94), 74 (230), 79 (68), 7C (230) |
| $2108 | map of layer 2 | 00, 58 (9), 59 (11), 71 (39), 74 (46), 75 (67), 78 (230), 79 (48), 7C (44) |
| $2109 | map of layer 3 | 00, 24 (67), 2A (1: room 112), 2C (6), 58 (6), 5B (39), 5C (23), 68 (3), 6B (30), 6C (24) and more (the tool's line is longer than was kept) |
| $210A | map of layer 4 | 00 (230) |
| $210B | tiles of layers 1, 2 | 00, 01 (229), 04 (229), 13 (230), 22 (125), 33 (67), 52 (13), 62 (39), 64 (230), 72 (20) |
| $210C | tiles of layers 3, 4 | 00, 02 (229), 03 (230), 05 (39), 06 (113), 07 (45) |
| $211A | mode 7 borders | 00 (690 lines), 80 (230) |
| $2123 | windows of layers 1, 2 | 00 (230) |
| $2124 | windows of layers 3, 4 | 00 (230), 03 (6) |
| $2125 | windows of sprites, colour | 00 (230), 30 (109) |
| $212A, $212B | window logic | 00 (230) |
| $212C | main screen | 00, 01, 02, 13 (230 each), 05 (229), 11 (229), 04 (18), 15 (15), 16 (5), 17 (144) |
| $212D | sub screen | 00, 01, 02, 04 (230 each), 10 (2: rooms 92, 94), 13 (47), 15 (8), 17 (100) |
| $212E | windows on the main screen | 00 (230), 04 (6) |
| $212F | windows on the sub screen | 00 (230) |
| $2130 | colour window, sub screen | 00 (230), 02 (230), 10 (39), 22 (6), 30 (229) |
| $2131 | colour maths | 00, 02, 21 (230 each), 25 (229), 01 (1: room 94), 20 (1: attract), 22 (13), 24 (38), 33 (9), 64 (2: rooms 34, 42) and more |
| $2133 | hi-res, interlace | 00 (230) |

Lines: hi-res 5,943,660; with colour maths 94,776,014; mosaic 0; window 1 empty 4,978,082 (45 scenes); more than 32 sprites 1,158,510 (in all 230 scenes, so already on the way to a level);
more than 34 sprite tiles 270 (rooms 38, 82, 210); writes to VRAM, colours or OAM while a line is drawn 1380 (all 230 scenes).

Never seen: modes 2, 4 and 6 (so no offset-per-tile), mosaic, interlace, overscan, hi-res by $2133, windows of layers 1 and 2, windows on the sub screen, windows combined by $212A/B. Those are drawn
all the same (interlace and overscan are not), but no picture has tested them.

HDMA: all 230 scenes write $2105, $210F, $212D and $2131 by HDMA (logos and title). Besides those:

| also | scenes |
|---|---|
| $2111 $2121 $2122 | 78 rooms (8, 12, 13, 14, 15, 22, 23, 25, 26, 27, 28, 29 ...) |
| nothing else | 57 rooms (36, 39, 46, 56, 59, 64, 65, 68, 69, 84, 94, 97 ...) |
| $2126 $2127 | 33: 1, 2, 6, 7, 9, 11, 16, 18, 19, 20, 21, 24, 35, 38, 41, 52, 120-127, 151, 152, 154, 193-196, 201, 211 |
| $2111 $2121 $2122 $2126 $2127 | 12: 3, 4, 5, 17, 70, 71, 72, 76, 77, 153, 155, 156 |
| $212C | 12: 53, 66, 67, 86-89, 174-178 |
| $2121 $2122 | 9: 98, 109, 171, 197-200, 202, 203 |
| $210D $210E | 7: 62, 63, 166, 191, 192, 222, 223 |
| $2110 | 6: 10, 45, 50, 104, 128, 129 |
| $2112 | 6: 40, 102, 149, 150, 167, 172 |
| $2110 $2111 $2121 $2122 | 3: 51, 74, 75 |
| $2111 $2121 $2122 $212C | 3: 82, 83, 85 |
| $210D $210E $2111 $2112 | 2: 34, 42 |
| $2111 $2112 $2121 $2122 | 1: 105 |
| $2100 $210E | title and demonstrations |

The CPU writes $2100 inside a picture in every run: $8F in video frame 0 (line 4), $0F in frames 365 (line 1, dot 244) and 366 (line 4, dot 251), and $8F on the way into the level (frame 1399,
line 5, dot 186, in 229 runs); five rooms once more later (lines 1 to 8). The mode 7 matrix ($211B-$211D) is written all the time, as a multiplier.

## Compared with Mesen2
`tools/check_video.py --exe build/frontend/dkc1_headless`, parity mode, every pixel of 256 x 224 (512 x 224 when either side has hi-res lines). Numbers as the tool printed them, added up by scene:

| scenes | command | runs | equal | different |
|---|---|---|---|---|
| title from power-on: logos, "Nintendo presents", the gramophone, the first demonstration; every 20th logic frame | `--scenes title` | 1 | 135 (9 hi-res, 133 not blank) | 0 |
| one room for each of the 29 sceneries of docs/levels.md, every 20th | `--scenes kinds` | 29 | 2813 | 0 |
| screens, every 40th: start, world, cranky, candy, funky, pause, bonus, gameover, practice, water, codes, language, contest, team, attract, random, ending, beat:224, beatlast | `--scenes <name> --every 40` | 19 | 1989 | 0 |
| all 229 rooms, every 20th | `--scenes rooms:1-229` (ten a call) | 229 | 22213 (97 in each) | 0 |

A run of `room:n` has 97 pictures, of which about 30 lie in the room itself (the rest are logos, title and menus on the way); the Kong leaves many rooms or dies in them early (docs/levels.md, "frames").
`tools/pclockstep.py` had compared three pictures in each room before (docs/levels.md).

Before the first result the probe was wrong, not the program: tools/lua/video.lua counted no logic frame while the start runs in bank $00 and saw reads of the pads only with DB = $00 or $80, so
its frame numbers and the replay were not the game's: title 56 equal, 79 different. It now counts as tools/lua/lockstep.lua does.

Is the check awake? The same check with something spoiled (build/frontend/faults/):

| spoiled | noticed |
|---|---|
| layer 2 shifted by a pixel | `--scenes title,room:1`: 77 pictures equal, 155 different |
| no drawing in pieces when the CPU writes | **not noticed**: `--scenes title --every 2 --start 150 --span 3 --frames 420` (every picture around video frames 365 and 366, where $2100 is written on lines 1 and 4): 135 pictures equal, 0 different, with and without. The rows concerned are probably black there. The write of frame 1399 (into the level) was not looked at. So nothing here proves that the pieces are needed, or that they are right |

## Not tested, open
- What is listed above as never seen. The limits of 32 sprites and 34 tiles are reached by the game, but no fault was planted in them here, nor in hi-res colour maths and $2103's first sprite:
  in ../dkc2 pictures did not notice such faults.
- Play deeper into the levels: random input stays near the start, and about 30 pictures a room is little.
- The scenarios that start from the battery memory of another one (`load`, `erase`, `contestload`): check_video.py does not support them.
- The developers' timing model (`--enhanced`): there is nothing to compare its pictures with. The same drawing code runs, one piece a line.
- A state saved in parity mode lies in the middle of a picture; the first picture after loading is not shown (sdl_main.c, `half_picture`), the following ones are compared by the tests of states.
- How it looks on a display: docs/frontend.md, "What a person has to try".
- Mesen2 is the reference, not a console.

## Speed
Not measured by itself. `tools/check_window.py frame_time` gives the whole frame (game, picture, sound, window): mean 3.8 to 4.9 ms on this machine under a load of 20 to 40, of which the window with
SDL's software renderer 2.4 to 3.0 ms (docs/frontend.md).
