# A level's frame, its beginning, camera, vblank and light ($808279-$80B5FF)
C: `c/levelrun_start.c` (a level begins), `_frame.c` (step, logic, pause), `_camera.c`, `_sprites.c`, `_vblank.c`, `_light.c`; shared names in `c/levelrun.h`. Names: `cfg/labels.d/levelrun.txt`, `cfg/ram.d/levelrun.txt`.
The kernel's routines in between ($80A202-$80A2DA, $80A8B7-$80A9A2, $80AF85-$80B01E) are in docs/kernel.md. The scenery words are ours. "Probably" = a guess.

## One frame
RunLevel ($809723) is the step of the list while a level is played. It takes two routines from the table $80C56C, by LevelNumber:
1. **first word: what is sent in the vblank** (21 kinds, `jsr` - it runs right behind the `wai`, and sends what the frame before has prepared);
2. **second word: the logic** (18 kinds, `jmp`).

Every logic routine: `ReadPads`, pause, then MakeObjects ($BDF8C4: objects that come into reach), `$BF8000` = all objects, then its own part (FrameJungle ...: these 18 places have names of their own, the comparison sees them in every frame).
Differences: 8097FA and 80982F stop a sound and clear $7F3769 when the frame belongs to the pause; the ship (809A10) moves the camera itself, with the height that the waves gave put back behind it; in level 94 the house (809AB6) reads no pads, so there is no pause.
**From the objects the game may not come back**: a death or a finished level starts the map from inside. The original sets up a new stack; in the PC program the C that called is dropped (docs/TRAPS.md).

**The pause** ($809B0D): the frame is not counted. PauseTime ($1E33) is 16 when it begins, only when it has run out a press counts: Start goes on; Select goes to the map ($80E1BE, does not come back) if the level was won before (LevelMarks, bit 0, of the place it was entered from, LevelOnWay $0563), but not on the ship (104), in the caves of the bosses (224-229) and in rooms with flag $0400. The animals are lost.
Start pressed while PauseTime still runs sets it to 16 again.

| vblank | logic | scenery | levels, for example | sent besides map, sprites, palettes | logic besides camera, sprites, fade |
|---|---|---|---|---|---|
| 808C80 | 809738 | jungle | 8 12 14 22 | colours $10-$7F, rain, sky | rain and storm, clouds |
| 808D53 | 809738 | tree tops, ropes | 13 113-117 | the same, further away | the same |
| 808CF0 | 8097D1 | snow | 36 40 102 | snow, three stages and storm | $818F0E: how much snow |
| 808DC4 | 80979C | under water | 34 42 62 63 166 | two HDMA tables that bend the picture | vertical camera, waves, bubbles |
| 808E48 | 809766 | caves | 1-7 9 11 16-20 | colour by x (flag $0008), fires (flag $0004: 20) | fires $819370, lights $80B79F |
| 808F38 | 809766 | the treasure below the house | 71 76 | keeps the Kong right of x = $B080 when the ship is won | |
| 808FAC | 809850 | mine, swinging lamps | 43 44 47 48 57 58 | light at SwayX, SwayY | lamp $80B8A8 |
| 80900E | 80987A | mine, mist | 10 45 50 51 74 75 | mist | mist, $819370 |
| 80906C | 8097FA | mine | 39 59 140-142 | lights | lights |
| 8090D3 | 80982F | mine, torches | 46 56 204 | a second layer as wide as the first | |
| 809147 | 8098A5 | green mine, lantern | 49 60 130 131 205 | light of the lantern | a sound asked for in $FC ($BFFD71), lights, $80B8A8 |
| 8091A6 | 8098A5 | dark mine, lamps switched by barrels | 54 55 61 73 132 133 | darkness with a light in it | the same |
| 809205 | 8098DA | factory | 64 68 96 97 99 | the level is layer 2, layer 1 in front of it | |
| 809456 | 809972 | dark factory | 65 69 100 146 147 163 | light on and off | objects hidden while drawn ($BF845F, $B8840C) |
| 809336 | 80990A | temple | 53 66 67 82 | the big thing on layer 2, tiles that move | |
| 8093C5 | 80993D | ice cave | 98 109 171 197-203 | 16 colours that glitter, sparks | vertical camera unless flag $0020; $81CDED |
| 8094DC | 8099A1 | village in the trees | 84 164 169 179-182 206 | | |
| 809553 | 8099C5 | forest | 101 165 170 183-188 | | |
| 8095C6 | 8099E9 | caves of the bosses | 224-229 | scroll values for HDMA | |
| 809614 | 809A10 | the ship | 104 | the camera follows the waves | 128 lines of deck, $7F0201 |
| 8096D4 | 809AB6 | the house | 92 94 | two colours | |

## A level begins
LoadLevel ($808279), a step: stops interrupts, sets the bank, comes to $8082AF (LoadChosenLevel; `LEVEL=` of the PC program and `room:n` jump in between, so $808279 itself stays the original's: from C the jump of `LEVEL=` would not be seen). Then LoadLevelParts:
memory cleared, letters K O N G lost if it is a new level and not a room that comes back; picture off; music; tiles, map, colours (loader); effects of the level; palettes; the Kongs and their way in; bananas; then FinishLoading: lights of some rooms, fade in with step 3,
camera and 32 columns of map, list of objects, counter of lives, and `restore_collected` when the player comes back from a room of the same level.

**The way in**: MakeKongs ($8084D0) ends in CallLevelSetUp, a jump through $BFFDC8 (a word for each of 230 levels). Eleven routines:

| routine | what | levels |
|---|---|---|
| 8088F6 StartStanding | both stand there | 103, for example 13 15-17 19 21 25 |
| 80878F StartRunningRight | from 80 pixels left of the start, speed $0300 | 81, for example 1-7 10 20 |
| 808739 StartRunningLeft | the other way round | 32 71 76 92 94 195 202 |
| 8086E3 StartShotIn | up from below, speed $0C00, alone; all other objects wait | 8 9 11 14 22 111 117-120 124 133 |
| 80882C, 808824 StartWalking | out of a house or cave: WayOut ($8088A8) says how far; the second differs in the state only ($41, not $31) | 36 102 106 107 109 197 199; 27 80 87 103 152 159 163 220 |
| 808929 StartSwimming | | 34 42 62 63 191 192 222 223 |
| 808747 808753 80875F 80876B | with the animal 9, 11, 10, 12 | 210, 211, 108, 166 |

State numbers given: $31 $32 $41 walks in, $46 runs in, $47 shot in, $2B swims ($30 on an animal), $14 stands on an animal, $0C the second one is not there. OBJ_OWN1 = where he stops. ObjectsWait = 1 until he has arrived, 8 for the shot.
AnimalOfKong ($0512, $0514): 1 or 2 = shall get one, then the object. AnimalBrought ($055D) comes from the level before, if flag $0040 of the level allows it.

## Camera ($809BFA), sideways levels
Two springs in 1/256 pixel: way = goal - place; speed += (way - speed) >> gain; place += speed >> part.
- x: the goal (left edge) lies 128 pixels left of the Kong, moved by 3/32 of its speed in the direction of the run (the faster, the more is seen ahead), plus CamAhead. gain 3, part 5. Not more than 8 pixels a frame: one column of map can be drawn. While GameFlags $80 is set, HurryFrames counts to 15 and takes pairs from $809C5D: gain 1, part 5 down to 2.
- y: the ground below the Kong, 160 pixels under the upper edge, not the Kong itself: jumps do not move the picture, except above line 48 or with GameFlags $08. Limits come from the zones of the level (`limit_camera_y`), and so do gain and part: 4, 6 or 3, 4 ($BCB0C1). About to leave the picture below, or falling faster than $0600: 3, 4 (ice cave 2, 3). Way below 32/256 pixel counts as none.
- LookAtOnce ($1E29): another object for one frame. ShakeSize ($1B0B): every fourth frame up and down in turn, half as far after each pair.
- Limits ($809C9D): CamLeftmost, CamRightmost, y 0-$0200 (ice cave: no lower limit). Levels with LevelLook 3 (water) and 9 (ice, no bonus room) use the vertical camera of docs/screens.md.

## Sprites ($80A15E)
Order in the buffer at $0200: small objects (each one large sprite, x and y in 1/256 pixel of the picture), bananas counter, sprites of $B8B655 and of the counter of lives, all objects by layer, bubbles (water), later the ropes. SpriteBits ($80A54D): for each of 128 sprites the address and the bit of "large" at $0400.
UploadLimit ($3C), the share of the vblank for pictures of sprites: $2C, in water $1C, while it snows $14. Letters: RunLetters ($80A74D) shows the found ones for a time.
Banana counter: BananasShown runs after BananasOwned by one a frame; when it would reach 100 a life is given and it starts again; rooms with flag $0400 count up to 999 and give none.

## Colours that change
Tables in $7F: NOW ($7F0200), STEP ($7F0AB8), GOAL ($7F1370), three words for a colour: red in the high byte, green and blue where they stand in the colour word; the bits below are the fraction.
- **Snow** ($B99B1C, 128 colours): a level begins with StartSnowColours: goal half as bright, the first 32 without the little white the others get; later only these 32 change: TurnGrey, TurnDark, TurnWhite, TurnStorm set other goals; a step is 1/32 of the difference.
- **Jungle** ($B9A1FC, 112 colours, and 132 in the sky's HDMA table): PrepareEvening or PrepareNight, then DarkNow follows DarkWanted (0-32), one step in 8 frames. $80AF3D, $80AF61 begin in the dark: 256 frames at once.
- **Lightning**: plans of 128 words at $81907E (sound) and $81917E (light), by FrameCount. For one frame everything is in moonlight.
- **Mist** ($80B4E1): 15 greys made with the multiplier of the picture chip, density MistNow follows MistWanted one step in 32 frames; a wave runs down the picture in two HDMA tables of 57 entries that take turns.
- **Light** ($80B3EE): a cone from HDMA tables: $7E2000 and $7E2402 write colours line by line ($2121, $2122), $7F0200 and $7F0500 take turns for channel 1 (set up by the load). They are entered further on if its top is above the picture.

## Tables
| at | size | by | why it ends there |
|---|---|---|---|
| $80C56C | 230 * 2 words | level | code at $80C904 |
| $BFFDC8 | 230 words | level | data of another kind from $BFFF94 on: values that are no addresses of these routines |
| $808BBC | 64 bytes | time | the reader folds 0-127 to 0-63; $808BFC is read as the next table |
| $808BFC, $808C0C | 8 words each | FrameCount & $0E | code at $808C1C; pictures of snow in bank $DE |
| $808F30 | 4 words | FlashFrames - 1 | set to 4 at $BEA8C7 only; code at $808F38 |
| $809C5D | 16 pairs | HurryFrames | it stops at 15; code at $809C9D |
| $80A54D | 128 pairs | sprite | code at $80A74D |

## Slips and leftovers of the original
All are kept in the C.
1. The vblank routines read $808BBC, $808BFC, $808C0C through the data bank, which nobody has set. On the ship (104) the first picture has bank $B5: camera and sea are out of place for one picture (`here16`).
2. $80900E writes 16 bits to $2112, so $2113 gets the high byte; not seen, the mist's HDMA table sets layer 3.
3. $808E48 limits the low byte of the camera's height for layer 3, but sends the unlimited high byte.
4. $80B3EE sets the start of channels 2 and 3 only in odd frames when the light's top is in the picture. $80B1D1 and $80B3A2 choose the table for channel 1 the wrong way round first; it is set right before anything is seen.
5. PrepareEvening does not limit blue * 5/4: the strongest blue would become dark. TurnGrey reads each colour one byte off.
6. FollowX lets the carry of a subtraction into the goal: 1 pixel.
7. $8089B4: when the fourth stage of snow goes back to the third, $420B is written with 16 bits, so $420C gets 0: no HDMA in that picture.
8. $80C3ED adds the carry that WhichKong ($809BAE) leaves by chance to a place.

Never reached by anything found: $809730 (4 instructions), $809D45, $80A005, $80A335, $80894D (an older vblank routine), LoadLevelAgain ($8082D2, only in the unused list $81EF), four of WayOut's levels (they begin in other ways in this version), ShowOnly ($0535) with its four corners in DrawSprites.

## What no comparison has run
Instructions that no comparison call by call has run (checker of 2026-12-24 17:05):
- $8082D2 LoadLevelAgain, $808344 LoadLevelPartsAgain: nothing starts them; each part they call was compared.
- $8082B3 (level 0 becomes 22), $80844B (back from a room: RestoreCollected), $809F6A (a column in a vertical level), $80A3B3 (999 bananas), $80B059-$80B063 (the thunder's sound in a storm).
- $809B5F-$809B81, Select in the pause: seen in a whole play only (below).

Limits never met with exactly their number, compared by hand in the listing: $80840B, $808435, $808447, $808AB6, $809E3B, $809F32, $809F37, $809F51, $809F56, $80B04F, $80B054 (equal or not); $809317, $80A33F, $80A877 (less than $80, 999, the room in the buffer); $80A3AE, $80AE4C (ends of loops); $80A32C, $80A331 (nobody uses the result); the pairs `cmp #$8000`, `ror` at $809A39, $809CF3, $80A023, $80A05B, $80A0A9 (halving with the sign).
**LoadChosenLevel** once differed in a real call (level 71): $2100 and two writes more in the original. The NMI is switched on at its end; inside the vblank it comes at once, in the checker still before the `rts`. Setting just that condition gives exactly this difference.

Never called by the game in our plays, only compared with invented values: TurnWhite, TurnDarkGrey, TurnDark, TurnBack, ShowLetter.

The way out of the C (a call that does not come back) is not seen call by call; it was seen in whole plays, with and without the C: a life lost (level 36 seed 2, 43 seed 12, 191 seed 13), a level finished (recordings goal22, goal224), the pause left with Select (a recording of our own: `pause` of cfg/scenarios.json with the mark of the won level set by hand, $0599 bit 0).
In recordings the program's fingerprint of low memory contains the dead stack, which differs with C (fewer return addresses). There all memory was compared at chosen frames without $0100-$01FF, $02D8-$02FE and $2C/$2D, as tools/playcheck.py does it; the other fingerprints in every line that has them.
ASSUME in RunLevel and the logic (assume_objects, assume_queues), each from the ROM: types of objects below 121 (the table $BF817C ends there); animation places in the ROM or small counts (carts, lit platforms), never $01xx; no upload from the stack page; FrameMark not above 1 (each write puts 1 there).
**RunLevel with many invented values** still showed differences (levels 13, 22, 34, 104; 30 states for each of 300 calls), from states the game cannot be in: they lead into code that reads below the stack's pointer. There the original has X and $972B, original() has $FFFE. In a copy of the program that puts exactly the original's bytes there, the same invented states gave no difference in all four levels: the two calls are right.
LogicShip and LogicMine differ in the same way for a stage $10 of type $6C (its table $B6CAA7 has 9) and for a map address in the stack page (the ROM's 14 are at $818B94).

**Lead's check, 2026-12-24**: rooms 9, 46, 55, 65, 77, 84, 98, 104, 118, 140, 201, 224 with seeds 81-95: no difference that comes from this area's C. Three with invented values were traced to states that cannot be: a Kong's state $9A (now refused in assume_objects), a jump
that led the original into the table at $BFFDC8 (the checker refuses that by itself now), a part of the ship's boss whose partner is the "slot" $A5CD. Planted by the lead: 5 faults, 4 found; the fifth, the camera's `way < 0x20` ($80A101, an `and #$FFE0`, no compare, so nothing
aims at it), was compared by hand. 7 plays of 4000 frames and 47 recordings identical with all published C.

## Open
Who puts something else than 0 into LevelFlags $0010 and $0200; what $80A227, $80A1F3 are (data nobody reads was found).

## Checks' repeat, 2026-12-24, 21:30-22:40 (check published at 21:28)
**Not compared**: of the 4991 instructions of $808279-$80B5FF, 232 had run in no comparison of this area's own cover file; with the cover files of all areas (the rooms of each look, build/check/acc) 73 are left:
$8082B3(2) $8082D2(12) $808344(10) $8083E8(5) $80844B(2) $8088DE(4) $8088EA(2) $8098CA(1) $809B5F(13) $809E27(1) $809E33(1) $809F6A(2) $80A344(4) $80A3B3(1) $80A79A(2) $80A7AB(2) $80B04C(9).
Those not in the list further up were read against the listing now and agree with the C: $8083E8 (look 3 without flag $0400: limit of the queue $1C), $8088DE-$8088ED (four constants of a table of looks), $8098CA (an effect asked for),
$809E27 and $809E33 (camera: flag $20, level $5C), $80A344 (999 bananas: the count shown starts again), $80A79A and $80A7AB (the third and fourth letter shown).
**The open difference of run_level** ($809723, levels 57 and 171 seed 82, VRAM byte $2077) was three things, all from invented states the game cannot be in:
1. The old one (byte $2077, $29 for $09): an invented entry of the upload queue ($172C) with its source at $00:20C7 and $80 bytes, a copy out of the registers $2100-$2146. With $213C/$213D read as 0 in both versions: no difference;
   as they are: 1. The C takes no time, so the beam's place differs. `assume_tiles` refuses sources in the registers now; the writers ($BBA7DD, $BBA9AE, $B58366) take sources from tables of the ROM.
2. Level 171, 28 FAIL of the logic and frame routines of other looks: FetchMapColumn ($818705) leaves the map's bank (BlocksBank) as data bank; in the ice cave that is $E1 and the forced routines of looks with columns read ROM
   where the C reads memory. `assume_map_in_columns` (c/ground_map.c): the fetch routines for columns run only with a map in columns, whose bank is $80. Counted from the ROM for all 230 levels: maps 5 and 8 (looks 3 and 9, 9 levels each) are the ones in rows and only their logic calls the fetch for rows; "0 of 230 levels do not fit".
3. `brk` at $80687A in the C: an invented entry $F5 of DrawOrder ($0AB1). $80A202 fills it with the slots 0-$32, $B88477 and $B6E7DC only exchange entries: `assume_objects` says so now.
After them: level 57 `21 PASS, 110 FORCED, 5 WEAK, 0 FAIL, 10 NODATA of 146 routines`, level 171 `17 PASS, 88 FORCED, 5 WEAK, 0 FAIL, 36 NODATA` (the other looks' routines are impossible there now), level 34 `16 PASS, 89 FORCED, 3 WEAK, 0 FAIL, 38 NODATA`.

## Second round, 2026-12-24, 23:20-23:45
- **An ASSUME that real calls broke** (found by frames): `assume_objects` said that an object's place in its animation ($116D) is below $100 or in the ROM. In the recording beatlast the last boss
  (type $6C, slot 8, animation $1A8) has $0110 there in real calls: it keeps the place in its list of moves in that word (c/enemies2_king.c, `LIST`), as other types keep counts there.
  `tools/ccheck.py run_level --replays beatlast`: FAIL, 326 differences. The ASSUME is gone: only code that steps a running animation reads the word as an address, and it says so itself
  (c/objects_anim.c, `in_scripts`). After it: `1 PASS, 0 FORCED, 0 WEAK, 0 FAIL, 0 NODATA of 1 routines`, 1146 real calls compared. The ASSUME was the lead's of the afternoon, not one of the three of 21:30-22:05.
- `assume_level_step()` (c/levelrun.h) is all the step relies on at its entry: the level's number below 230, the blocks' bank $80, $D0 or $E1 (the table of the 14 maps), the objects, the queues.
  It is exported for C that hands the step to the original's code (the frame of a level, c/frames_kernel.c): frames' open point "40 of 68639 invented calls of level_frame differ" was looked into with
  `NATIVE_STATE=1 NATIVE_ALLFAILS=1` on its part 6 (8 recordings of travel): 12 differences in memory, none a read of the free stack. 10: an invented entry of the upload queue ($171D, $1724) makes the
  DMA at $818CDC copy the latch $2137 into VRAM, one byte that depends on time. 2: an invented bank of blocks, $07, makes the map's code read registers. With the check's new rule for the DMA and
  `assume_level_step()` in the frame's wrapper (tried in a copy): 0 differences in memory in the same part.
- The queue's test (`in_registers`, `reaches_stack`) now follows a DMA behind $FFFF to $0000 of its bank.
- Level 57, the lamps: after the ASSUMEs of 21:30 the area's run showed 62 of 253 and 16 of 194 instructions for logic_lamps and frame_lamps. Checked alone (`tools/ccheck.py logic_lamps,frame_lamps --levels 57 --seeds 82`):
  216 of 253 and 189 of 194, 0 differences; of 2624 invented calls 1164 are impossible, the first of them for an invented bank of blocks. The low figures were the area's run sharing its time among 146 routines.

## Third round, 2026-12-25 (what `make test` found)
- **LoadChosenLevel ($8082AF), real calls** (recordings bonus, playlevel10; level 78): the original wrote $2100 twice more than the C. The routine switches the NMI on in its last instruction but one;
  inside the vblank the NMI comes at once, before the `rts`, and its handler ($80A97A, then $80A98E: the logic was interrupted) writes $8F and the brightness to $2100 and returns.
  The C takes no time: in a play the same NMI comes right behind the routine, with the same two writes. Both are right for the game, which is why the plays against Mesen2 and the recordings agree;
  only the place where the comparison ends was different. The check now holds the NMI back until a routine that returns is over (`nmi_hold`, pc/src/timing.c), on both sides.
  After it: PASS, 6 real calls compared; a fault planted in the C (`$4200 = $80`): FAIL, 3 differences.
- **logic_forest forced in level 150** (the Kong's buttons differed, 1 of 79773): an invented TwoPlayerTurn of $FE72; RunButtons ($BFB310) takes the pad's words at $0504 + 2 * turn, here the stack's page,
  which holds other return addresses under C. `assume_objects` now says the turn is 0 or 1, with its six writers. After it: 0 FAIL in the same run.
- **logic_cave** (recording playlevel1) **and logic_boss** (playlevel227, "brk executed at $B600B9") did not come again with the check as it is now: 0 FAIL in both recordings. Their states were not seen;
  probably reads of the free stack, which the check refuses since 23:56. Not proved.

## Finishing, 2026-12-25 evening
**The two faults of the lead's hunt** (build/handoff/faults.md) are states the game cannot be in; both are refused now, each with its reason from the listing:
- logic_cave (playlevel1): an invented map bank `$D5` = $26 led ShapeAt ($818103) through `[$D3]` into the stack in use. `$D3`-`$D5` and the map's limits are written by $818C66 alone
  ($818C74-$818CAB, from the table of 14 maps at $818B94; the address also at $818B77/$818B87), so run_all_objects begins with ground's `assume_level_map()`.
- logic_boss (playlevel227): type $70 with state $FFCD went past its table of 15 states ($B6D961-$B6D97E) into data. enemies2's C says so already (`TYPE_ROUTINE(o, 15)`), but its ASSUME is not in
  force when levelrun is checked alone (the type's routine then runs as the original). assume_objects has the line too. This holds for **every** type with a table of states: when one area is
  checked alone, the other areas' ASSUMEs are not there. Not changed here (the runtime is another project's); the lead has it in the report.
With the two states put in again by a hook (build/scratch, a copy of pc/src/native.c): refused, 0 differences in both recordings.

**Never compared, before 73 instructions, now 37** (all cover files, `tools/left.py --area levelrun`):
- closed by real calls: $8083E8-$8083F3 (a level under water: rooms 34, 92), $80844B (back from a room, room 34), $809E27 (look 9 with the flag $0020, which only rooms 197 and 202 have: room 197),
  $809F6A (rooms 34, 92), $8098CA (dark mine, room 54).
- closed in the same runs, by real or invented calls (the cover file does not say which): $8088DE-$8088ED (way_out), $80A344-$80A34D and $80A79A/$80A7AB (letters), $80B04C-$80B063 (the thunder: room 111), $80A3B3 (the three digits at 999 while the count
  goes on: a hook sets the digits, the game cannot get there below 100 bananas, and at 100 they are set to 0).
- **read, not run** (37): $8082B3-$8082B6 (2: level 0 becomes 22; the check's own choice of the level happens at $8082AF, inside this call, so the original does not come back from it and the
  call is not compared. Read: `lda #$0016; sta $3E`); $8082D2-$8082EA (12, LoadLevelAgain) and $808344-$808364 (10, LoadLevelPartsAgain): nothing calls them, and an invented call ends in the
  talk with the sound CPU, which the check holds back ("no return" at $8AB20E, $8AB20C); each part they call is compared by itself; $809B5F-$809B81 (13, Select in the pause: leaves the level
  and does not come back; seen in a whole play, recording `pause`).
Checks: `tools/test.py --only c-levelrun`: 17 PASS, 112 FORCED, 3 WEAK, 0 FAIL, 14 NODATA of 146; `tools/results.py levelrun`: 0 of 146; plays 1 and 57 and recordings playlevel1, playlevel227 with
the C identical. No routine was added or changed but by the two ASSUMEs, so no fault was planted in the C; the two states above are the test of them.
