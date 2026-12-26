# The ground, the map of blocks, scenery, bananas, saves, the parade: banks $81 and $B8
C: `c/ground.c` (heights), `_map.c` (columns and rows of tiles), `_colours.c`, `_effects.c`, `_cast.c` (all bank $81); `_bananas.c`, `_sprites.c`, `_level.c`, `_save.c`, `_names.c`, `_zones.c` (bank $B8); shared
names in `c/ground.h`. Names: `cfg/labels.d/ground.txt`, `cfg/ram.d/ground.txt`. The ends of $B8 that belong to others: $B882CF (kernel), $B8982F (loader). $ = hexadecimal. "Probably" = a guess; the rest was read
in the code and compared with the running original.

## The map of blocks
A level is a map of blocks of 32 x 32 pixels, 4 x 4 tiles. 14 maps, chosen by number at $818C66 (A = 0-13, a constant in each of the loader's routines). Six tables, each with 14 rows; each ends where the next one
begins, the last at the code:

| table | row | what | goes to |
|---|---|---|---|
| $818B94 | 3 bytes | address of the map | $D3, $D5 |
| $818BBE | 3 | address of the blocks, 32 bytes each; bank 0 = the map's bank, $D6 is $80 then | $1B11, $D6 |
| $818BE8 | 2 | where the picture chip has the map | $1B13 |
| $818C04 | 3 | shapes, 2 bytes for each block | $D7, $D9 |
| $818C2E | 2 | how many blocks have a shape; the ones behind them are only seen | $DB |
| $818C4A | 2 | routine for the ground | $1B0F |

- A word of the map: bits 0-13 number of the block, bit 14 turned left-right, bit 15 upside down. The tiles in it get the flips, too (exclusive or).
- **12 maps are stored in columns**, 16 blocks from the top down, so a level is 512 pixels high: address = map + x / 32 * 32 + row * 2. **Maps 5 (water) and 8 (ice cave) are stored in rows** of 64 blocks, for places
  as high as they are wide; y = $7000 is the upper edge of row 0.
- When the camera has moved by 8 pixels, one column or row of tiles is fetched into a buffer ($092D, $08AD; the second layer's $C0 further) and sent by DMA in the vblank. The second layer's map lies $4B00 bytes
  behind the first one's (temple, factory, mine).
- Bug: where a level with two layers begins, the routine for maps in rows runs, too (no `rts` at $809F4A) and fills the row's buffer with nonsense from bank $80; the next call puts the right row there.
- Slip: in the routines for rows the carry of an addition gets into the next one. In real places it is never set; the C keeps it.

## The ground below ($818000, $818003)
Question: height of the ground at x, for an object (its y counts upwards). Answer in A: a height, $FFC0 = none, $0800 = full up to the top. $9C (GroundShape) has the shape that was met, $9E the shape at the
place itself. How: the block at the place; if it is full there, go up block by block until one is not; if it is empty, one block down (the ice cave: until something is found).

**A shape** is one byte for each half of a block (16 pixels wide): bits 0-5 form, 6 and 7 the flags below. The form gives the height 0-31 at x = 0-15, by a jump through $8184C9:

| form | height |
|---|---|
| 0 | empty |
| 1-8 | flat: 31 27 23 ... 3 |
| 9-16 | x / 4 + 0 4 8 ... 28 |
| 17-25 | x / 2 + ... |
| 26-35 | about 0.7 x + ..., from the table $8186E5 |
| 36-46 | x + ... |
| 47-53 | 2x + ... |
| 54-58 | 4x + ... |
| 59, 60 | half flat, half steep |
| 61, 62 | 31, 15 |

Turned blocks have x mirrored. 63 occurs in none of the maps. The water has a table of its own ($81844B) with larger steps, and forms + 32 hang from above.
**Slope**: $818409 has a class for each form: 0 flat, 1 = 1/4, 2 = 1/2, 3 = 0.7, 4 = 1, 5 = 2, 6 = 4. It goes into bits 0-2 of GroundShape; the player compares it with SlopeLimit ($F3). **Bit 5: a wall**: the shape
at the place is $41 or $45, a flat one with bit 6. Bit 7 of a class belongs to the entry before it (forms 59 and 60: slope 0 in the flat half).

Bugs of the original:
- "Is there a block?" is asked with the flags that `tyx` left, not with the number of the block ($8180FF, $81828A). So *place* 0 of the map counts as empty, whatever is there, and block 0 is looked up like any other.
- Ice cave: a `bit #$001E` left over from the other routine: where x modulo 512 is below 32 the ground is not looked for further down.

## Weather and colours
Records of kind 8 in a level's list of objects set EffectWanted ($1DF3); $818F0E lets EffectNow ($1DF1) follow, once per frame.
- Jungle: bit 0 rain, 1 dark, 2 lightning. The colours move in 32 steps between two sets (docs/levelrun.md: three words each); 239 go to the palette, the others are the sky's, line by line through HDMA.
- Snow, numbers 0-5: none, light, darker, grey, white, storm. The way up sets the colours of each stage, the way back others.
  **Bug**: back to stage 3 from more, EffectNow is not changed, so the step begins again in every other frame until another stage is asked for.
- **Sprites in the light of the level**: before a level begins the $6C6 colours of $BC81CC may be made darker into $7F2779: $81992F (half), $8198D8 (evening), $819A07 (dark), $819A72 (mist), $8198B9 (negative, for a light
  that is taken away). $8199B9 puts the colours back that shine by themselves.

## Effects
| routine | what |
|---|---|
| $819374 | cone of light at a fire: a window, left and right edge for each line. The six bytes before the fire's picture: slope up, slope down, place |
| $8197DD, $819489 | water: layers bend in waves of 22, 11, 10 and 21 lines, two sets of tables take turns. The other half of the waves has 12 where 11 would fit (slip) |
| $819AF2 | a lamp's light: HDMA channels 2 and 3 write two colours for each line, channel 1 moves layer 3. Four shapes; the one for the factory is never asked for |
| $81CBE1 | mist: 56 bands of 4 lines. The second table gets no end mark (slip) |
| $81CDED | ice: a spark at a chance place for 32 frames, then 8 to 135 frames none; 16 colours, multiplied by the picture chip |
| $81CC34 | matrix of mode 7 for the title |

## Bananas
No objects. `$B8B549` has a byte k for each level; `$B8C20D` + 2k the offset (from $B8C20D) of its list. **An entry has 4 bytes**, 0 in the first word ends the list:
word 0 bit 0 = kind; bits 1-9 = offset in the table of pictures (address in $B8C20B); x = (word at 2 & $FFE0) / 4; y = (word at 1 & $1FFC) * 2, downwards.
**A picture**: a byte with the number of columns, a byte with the number of rows, then the bits, column by column. Each bit is a banana, 8 pixels from the next.
$B8B6AC unpacks the list into groups of 16 bytes at $7EC000 (table in c/ground_bananas.c) and words of bits from $7ED000 on. The longest list has 165 groups, the most bits end at $7EDD1C.

Each frame ($B8B62F): the first group to look at moves by one step at most; all groups from there on that touch the picture are drawn as sprites behind the ones that exist, and the box of the played Kong ($C5-$CC,
from $BF8718) clears the bits it covers. A banana that is taken becomes a small object that flies to the counter in 32 frames and adds itself there; one above the picture is counted at once.
- Bug: no small object is free: the bit is cleared, and the banana is not counted. One to the left of the picture is lost the same way.
- Bug: when the table of sprites is full only the present group stops. Each further one writes one sprite over the high bits at $0400.

## Sprites that are no objects
- **Bubbles** ($B8865F): 18, five lists of words in $7F from $36B5 on; places in 1/4 pixel. Every fourth frame one comes from below. They sway by the table $B88728 (speed, frames). $B88733 makes three at an object.
- **Counter of lives** ($B8883B): the object in $1E25 with the balloon, a second one, two digits. $B8B655: pictures of a boss up to three times, and of a pair, at places of the screen in 1/16 pixel.
- **Order of drawing** ($B88477): the list $0AAF is sorted by layer with one pass back and one forth per frame, so after a jump of several places it takes some frames.

## Camera zones
Only for the camera that goes up and down (docs/screens.md). `$1E0F` = 2 * number of the zone. Under water (look 3) the table $B8ACAE with 196 zones, else $B8B481 with 20. Each table begins with the offsets of
its zones; one more offset is the end. **A zone**: x (2 bytes), room to the right / 4 (1), y (2), room downwards / 4 (1), then links up to the next zone. These are places of the picture's upper left corner.
**A link**: low 4 bits = neighbour, a signed step in the list, 0 = its number in the next byte. High 4 bits = side * 3 + condition; sides: left, right, up, down; condition 1: a mask in the next byte must have a bit
of $1E11 (the Kong is in the passage, $B6BC13); condition 2: the camera must stand beside (above, below) the neighbour.
The first link that the goal lies behind counts. Then the zone's edge opens to that neighbour, and the two other edges glide to the neighbour's as far as the goal is on the way; at the end of the way the zone changes.
The multiplier takes 8 bits: an edge that is 256 pixels or more away from the neighbour's glides by the rest only and jumps at the end. Kinds 7, 8, 10 and 11 of the table were hardly or never met (see "Not compared").
$B8A909 finds the zone at the beginning; a place in no zone would be looked for behind the table.

## Beginning and end of a level
$B883B8 a new game: 5 lives, 50 with the code (bit 2 of $056B). $B88425 puts NewObject at the level's start ($BCBF20: x, y for each level). $B8835B the second Kong. $B881FE the palettes: played, following, and
60 bytes further those of the second player's Kongs. $B88296 what bursts gives: a letter only once; every eighth "nothing" is number $15 instead. $B88131: the first Kong's slap on the ground (animation $67) defeats whoever stands in box $13; it does nothing in levels from $E0 on and in $68.

**$B884B6 leaves a level** (`go_on_from_level`; the picture is dark). 1 to 3 give the level's frames the steps at $81E3 and return; 4 goes on in the map ($808157) or at Cranky's ($80EA57), which set up a stack of their own and never come back:
1. LevelFlags bit $20 (bonus room): back to the level in $0565, with the steps at $81E3. $0565 negative: made positive, and first to the exit's own room (from one bonus room into the next). Level $61: if the Kong's exit leads to another bonus room, there.
2. bit $400 (an animal's room): the same, and the animal comes along again ($055F, $0561).
3. The exit's number ($1705) leads to a room with flags $20, $400 or $800: there, with what was collected kept.
4. Otherwise the level is finished. Bosses $E0-$E5 mark the way to the next world (`link_places`); $68 marks itself and the parade ($5E) as finished, puts the player at $16, saves and goes to Cranky; all others: FinishLevel, then the map.

## Saved games
The battery's memory: 6 slots of $116 bytes (table $B8957E: $B06008, $15C, $2B0, $404, $558, $6AC), slot = game * 2 + player; the second one only in a contest (two players against each other).

| offset | bytes | |
|---|---|---|
| 0 | 2 | exclusive or of all words from 4 on |
| 2 | 2 | their sum |
| 4 | 4 | ARER; NULL = erased |
| 8 | 1 | mode $42: 0 one player, 1 team, 2 contest |
| 9 | 4 | $46 frames of the minute, $48 minutes |
| 13 | 1 | place on the map |
| 14 | 1 | points for the percentage |
| 16 | 256 | a byte for each level: bit 0 finished, 1-6 bonus rooms, 7 by the second Kong |
| $115 | 1 | low byte of GameFlags |

- Lives, bananas and letters are not saved.
- Bug: GameFlags are written and read as a word; its high byte lies behind the end and is what was in memory there ($7F219F).
- A save of a contest is good only if both slots are. The first save makes an empty one for the other player.
- **Contest**: each player's game ($3E-$49, $056F-$0686, places seen) is put aside at $7F2331 and $7F2555; $B893B6 changes the turn.
- **Percentage** ($B89A38): how many bits of the marks are set in the levels that $BCC2B8 names; there are 101 to get.
- **Ways of the map** are not saved: $B89911 opens them again from the marks (list $B89986: level, two places) with `link_places`.
- $B06000: the language as a word of 8 letters. $B8932D: a slip, it gives up at the first name whose first two letters fit but not the rest; that cannot happen with the names there are.

## Names on the map ($B8A02A)
$B8A19C: level -> number of its name; $B8A29C: for English and German the address of a table of names (with language 4 the original would read behind them; the screen of languages is out of reach); the last letter has bit 7. Houses and the place of the last fight count for a level each when it is looked whether
nothing is left to get. $B89F9A shows a number in base 16; only code that nothing reaches calls it.

## The parade (level $5E)
The object behind $BF8364 has 17 states ($81D44F). 0-3 is the director: it reads 67 records of 18 bytes at $81D9FA: frames to wait, state, x, y, speed, layer, palette, script, address of the address of the name (0:
none); $FFFF and a last wait end them. Then the credits ($81F08F-$81F404) move up a line of the screen in two frames, and $B8974B starts the game again without coming back.

| state | what |
|---|---|
| 4 | crosses from the right to the left |
| 5 | from the left to the right; the name lights up at x = 288 and goes at 480 |
| 6, 7, 8 | the same for three in a row with one name: first, middle, last |
| 9, 10 | the scene of the two Kongs: five and two steps; they change layers in the end |
| 11, 12 | comes, stands for a second, goes back |
| 13-16 | 4, 6, 7, 8 with a faster animation |

Scripts ($81E1BC-$81EEA6): duration and picture, or a command $80-$88: again, call, go to, wait (used by none), three sounds, set a counter, count and go to. $81D311 shows the false credits of the last fight.

## Checks
116 routines, 2026-12-24, with the check of 19:31. Four parts: levels 22, 14, 34, 46, 36, 98, 49, 65, 109, 226, 20, 10, 45, 13, 27 with seed 6; eight recordings of menus and saves; level 94, the parade;
practice, contest, goal224, beatlast and ending. No difference in any of them. Best result of each routine: 102 PASS, 12 FORCED (compared in invented calls only), 1 WEAK ($81D5EA: only the way that waits; its end is in the recording of the ending), 1 not comparable ($B8974B, below).
FORCED: $8199A9, $8199B9, $81D0CE, $81D0DB, $B8990D, $B89590, $B89619, $B89911, $B89A38, $B89A81, $B89B0D, $B89F9A. Most are called by C of this area, so the check never meets them alone. $B89F9A has no caller that is reached.

`tools/results.py ground`: 0 of 116. `tools/replaycheck.py --only ground`: 19 of 19 recordings identical, among them all bosses, the last fight, the ending and a saved contest that is continued.
Whole plays, `tools/playcheck.py --only ground`: 2 of 2 (level 94) and 7 of 7 (levels 22, 34, 46, 20, 45, 12) identical.
Planted faults: one in each of the eleven files, found by ccheck in an earlier round; six more in the ways out of a level, the end of the credits and the saved contest, found by the recordings.

**Checks' repeat, 22:20** (check published at 21:28, with the full work for a level's real calls): `tools/ccheck.py ground --levels 7,84 --seeds 61`: 30 PASS, 74 FORCED, 1 WEAK, 0 FAIL, 11 NODATA of 116 routines; 171179 comparisons;
4220 of 4614 instructions run; 153 of 201 limits met exactly. `tools/playcheck.py --only ground --levels 7,84,94,171 --seeds 61`: 5 of 5 plays identical.
A fault planted in the taker of bananas (`top - 8 >= 0x81`, $B8BCF9) was not found at first: DrawAllBananas had used up its work in forced calls in the menus, where the sprite table's place is invented and the ASSUME refuses all of them. With that repaired in the check it is found (FAIL draw_all_bananas, 2 differences).
FetchMapColumn and FetchMapRow now say what they need: a map in columns (`assume_map_in_columns`, BlocksBank $80). The original pushes the map's bank as a word and pulls two bytes, so BlocksBank stays as data bank;
with a map in rows ($D0, $E1) it would then read the ROM where the C reads memory. No level does that: of 230, the 18 with maps 5 and 8 call only the fetch for rows (counted from the ROM's tables $B9801E and $80C56C).

**Never come back**: $B8974B, and $B884B6 on the way to the map or to Cranky. ccheck cannot compare such calls and counts $B8974B as a FAIL for that reason; the recordings are their test.

**Never run in a counted comparison**: 259 of 7287 instructions (banks $81 and $B8 without $B882CF and $B8982F, which belong to kernel and loader), after one more round with `--force 200 --seconds 20`.
(`tools/left.py` says 121 "in a range" for this area; it counts all of a routine with a NATIVE line as covered, so that number is smaller and means something else.) All were read against the listing, no difference found:
- Ways out of a level to the map and after a boss ($B884FD, $B88592-$B88649), $B8974B, and the end of the credits ($81D5F0-$81D600): the recordings go through them, memory identical.
- Out of room $61 into another bonus room ($B88520-$B88528), and $81EEB2, $81D4E3, $81EF3E, $81EF64 of the parade and the credits: only read here.
- Forms of the ground and the water ($818547-$81867E): all 1504 heights of both tables also calculated from the ROM's code and with the C, 0 differ.
- Slopes: the flat part of the forms 59 and 60, and bit 5 for the shapes $41 and $45 ($818222-$81823F, $8183AE-$8183CB).
- Camera zones: links of the kinds 7, 8, 10 and 11, a neighbour by its number, an edge that glides back.
- Bananas: no small object is free, one to the left of the picture, the sprite table is full.
- The parade: commands $83 and $84, which none of the 43 scripts uses ($83 is left out of the C), a routine for each frame, which nobody there has; $81D307 and $81D441 only choose the state's routine.
The list: $818222-8227(3) $81823B-823E(2) $8183AE-83B3(3) $8183C7-83CA(2) $818547-854A(2) $81854F-8552(2) $81855F-8562(2) $818567-856A(2) $8185A8-85AD(4) $8185BA-85CD(14) $8185F2-85F6(3) $81860E-861A(6) $818635-8641(6) $81865C-8664(4) $818672-867E(6) $81D307-D30A(2) $81D441-D44C(7) $81D4E3-D4EF(6) $81D5F0-D600(7) $81D937-D93E(4) $81D981-D9A0(16) $81EEB2-EEBB(4) $81EF3E-EF48(5) $81EF64-EF65(2) $B884FD-84FD(1) $B88520-8528(4) $B88592-8649(70) $B8974B-9762(10) $B8A17E-A17E(1) $B8AA38-AA38(1) $B8AA4F-AA66(10) $B8AA6E-AA85(10) $B8AA9C-AAA2(4) $B8AB75-AB8A(14) $B8ABFC-AC0C(8) $B8BBD2-BBDA(5) $B8BC36-BC3E(5) $B8BD6D-BD6D(1) $B8BD92-BD92(1)

**Limits never met exactly**: $B8B896; $818F54, $818F61, $818F72, $818F8A (cannot be equal, $818F2A has left before); $819910 and $81CE87 (equal gives the same on both ways); $B8859E-$B885BC (which boss: the recordings).

$B88131 was compared with an enemy put before the Kong by writing to memory, not in free play.

**keep_goal_in_zone ($B8A975) through screens' keep_goal_inside ($80C288)**, 2026-12-24, 23:30 (found by frames): `tools/ccheck.py screens_levels --replays travel22,goal22,water,team,contest`: 7 of 3839 forced calls
differ (the zone $1E0F ends $17 / $13). The three that are printed begin with an odd zone ($0F): in the screens that word is no zone. c/screens_levels.c:118 hands $B8A975 to the original's code (`original(0xB8A975, RTL)`),
so the ASSUMEs of this file (the zone is even and in the table: zone_record) are never asked. With `keep_goal_in_zone()` called there in a copy: 0 differences, 109 of 3707 calls impossible (94 before).
The C here is right; the line is the screens' owner's to change.

## Finish, 2026-12-25
- **The parade's scripts** (c/ground_cast.c): command $83 ($81D981) keeps the place and jumps to the routine named behind it (`jmp ($007A)`, A = the routine, Y = the place behind the command): the step is
  over when that routine returns. Command $84 ($81D992) is a sound on voice 4; no script has it. A routine for each frame (ObjEachFrameBank, $81D937) is called with the carry and overflow of the
  step's last sum; no figure of the parade sets one, so both were compared by aimed invented calls only (build/scratch/fin_player/hooks/ground1.c). Not found by a planted fault: the Y that $83 hands on
  (none of the routines the scripts name reads it, probably).
- `restart_game` ($B8974B) is of kind GO: it ends with `jml $808047` and never comes back. `wait_for_end_of_credits` ($81D5EA) ends with a jump to it ($81D5F0-$81D600): kind RTL_OR_JMP with
  `leave_to(0xB8974B)` since 2026-12-25: `ccheck.py wait_for_end_of_credits --replays ending --sweep`: 1 PASS, 13336 comparisons, 10 of 10 instructions; a copy that does not leave: FAIL;
  `replaycheck.py --every 1 ending_1 gameover_1`: 2 of 2 recordings identical.
- `scroll_credits` ($81EEEE) and `two_digits` ($B8A16B) have lines of their own; `two_digits` counts the tens by subtracting, so a number from $8000 on gives 0 tens (kept).
- **$3E in the middle of levels 48 and 49** is not changed inside a level: every store to LevelNumber is at a load. LoadLevel ($808279) takes `PlacesSeen[level]` ($7EF9FC,x) when PlaceFromList ($0527)
  is set (from the map, $80E133, $80E1C3). PlacesSeen holds the room where the level begins: its own number ($B89B2E), the room of the half-way barrel once it is broken (type $4A, OWN1, written at
  $BCB96C; levels 48 and 49: rooms $3A and $3C), the level again at its end ($BCB97B). Rooms $8B and $82 are where a bonus room gives back to: levels $30, $8B, $3A share one list of things ($BDB658),
  $31, $82, $3C another ($BDB9C0); the barrels that lead to a bonus room carry the room to return to (script $B5ACD9: ObjStep $8B9F; type $14 in level $31 at x $4AD1: OWN2 $82). So after a bonus room
  the same level goes on under another room number. Probably that is all; who else writes ReturnLevel ($0565) for these two was not followed: later.
- **The zone's y** (c/ground_zones.c): Top and Bottom are compared with the camera's goal ($1A4F), in the same unit; whether that is counted from the level's top or from ScreenBottom was not settled: later.
- **Type $5D** (c/enemies1_thing.c, $B6BC13; fin_things' file): inside = (x >= X) != (x >= OWN1) and (y >= Y) != (y >= OWN2): an exclusive or of two comparisons each, so the corners may stand in either order. Read, not run with both orders.
- "Probably" about bank $81 that is left: see the lines above; nothing else was taken up. Later.
