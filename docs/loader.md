# Loader: banks $B9, $BB, $BC
C: c/loader.c (copies, unpacking, sets, music), loader_level.c (what depends on the level), loader_sprite.c, loader_box.c, loader_map.c, loader_show.c, loader_makers.c (what the makers left). Names: cfg/labels.d/loader.txt, cfg/ram.d/loader.txt.
Sound: docs/sound.md. "Seen" = watched in the program or in Mesen2, "read" = from the code only. Numbers with $ are hexadecimal, others decimal.

## Loading a level
`LoadLevel` $808279 calls $808301 (at $8082C5), with the picture off; that one calls, in this order:

| | routine | does |
|---|---|---|
| 1 | $B98766 replace_level_71 | level 71 is entered as 76 when bit 0 of `$05EB` is set |
| 2 | $BCB791 clear_level_memory (at $80836A, in $808367) | 34 pieces of memory to 0 (list $BCB7B0) |
| 3 | $B98017 play_level_song | table $B983B6 -> one of 19 entries -> play_song with a number |
| 4 | $B98000 load_level_pictures | table $B9801E -> one of 31 entries: registers, map, tiles, palettes |
| 5 | $B98010 set_level_effects | table $B981EA -> one of 23 entries: HDMA tables, mixing of colours |

So what 3 to 5 leave in memory stays: the clearing comes **before** them.

The three tables have 230 words each, index `$3E`; they end where the next one begins, the last at the code $B98582. Most entries of the second differ only in numbers. What they all do:
1. `$32` = look, `$4A` = lower edge of the level ($0200, or $7000 for looks 3 and 9);
2. a set of registers (below), $818C66 (area ground) chooses the map of blocks;
3. sometimes $B999CA clears a map in VRAM; a set of tiles; then $B9906B the tiles that all levels need;
4. looks 0, 1, 4, 7, 9, 11, 12, 13: the far layer is drawn: the camera is moved over it column by column (8 pixels each), which writes the columns where the near layer's map lies; that is read back
   from VRAM to $7E2000 and written where the far layer's map belongs;
5. palettes with DMA from $B9; in some looks the palettes of the sprites ($BC81CC, $DF0 bytes) are made darker into $7F2779 first (area ground: $81992F, $8198D8, $819A07, $819A72, $8198B9).

### Looks
What the pictures show was looked at in the program, about 900 frames into the level named (random input). Numbers in this table are decimal.

| `$32` | entry | picture | seen in level | registers | tiles | map | levels |
|---|---|---|---|---|---|---|---|
| 0 | $B98590 | jungle by day | 22 | 1 | 1 | 0 | 21 |
| 0 | $B98597 | jungle in the evening | 13 | 1 | 1 | 0 | 12 |
| 1 | $B98711 | cave, brown | 1 | 2 | 2 | 1 | 4 |
| 1 | $B98725 | as the cave, without the far layer: level 76 only | not seen: the play had left it | 20 | 27 | 1 | 1 |
| 1 | $B9877B | cave, violet | 2 | 2 | 2 | 1 | 18 |
| 1 | $B9878F | cave, red | 7 | 2 | 2 | 1 | 5 |
| 1 | $B987A3 | cave, green | 18 | 2 | 2 | 1 | 5 |
| 1 | $B987B7 | cave in the dark with a cone of light | 19 | 2 | 2 | 1 | 6 |
| 1 | $B9883A | cave, other layers on the main screen | 24 | 2 | 2 | 1 | 6 |
| 2 | $B9890F | mine | 10 | 3 | 5 | 3 | 8 |
| 2 | $B98943 | mine, dark | 54 | 11 | 12 | 3 | 6 |
| 2 | $B9898D | mine in green mist | 49 | 10 | 12 | 3 | 5 |
| 3 | $B989F7 | under water, green | 34 | 4 | 7 | 5 | 2 |
| 3 | $B98A07 | under water, blue corals | 62 | 4 | 7 | 5 | 2 |
| 3 | $B98A17 | under water, red: level 166 only | 166 | 4 | 7 | 5 | 1 |
| 3 | $B98A27 | under water, deep blue | 191 | 4 | 7 | 5 | 4 |
| 4 | $B98A8B | snow and mountains | 36 | 5 | 8 | 7 | 15 |
| 5 | $B98B7C | wooden ways in the dark | 39 | 8 | 11 | 2 | 5 |
| 6 | $B98BC8 | the same with lamps | 43 | 6 | 9 | 2 | 25 |
| 5 | $B98C1D | mine with rails | 46 | 7 | 10 | 9 | 3 |
| 7 | $B98C60 | factory | 97 | 12 | 13 | 4 | 5 |
| 7 | $B98C6D | factory | 96 | 12 | 13 | 4 | 6 |
| 7 | $B98C71 | factory, dark | 65: black but for the Kong and bananas | 15 | 16 | 4 | 4 |
| 8 | $B98CEF | temple | 53 | 13 | 14 | 6 | 15 |
| 9 | $B98D66 | ice cave with crystals | 98 | 14 | 15 | 8 | 9 |
| 10 | $B98DCA | houses in the trees, green | 84 | 17 | 18 | 10 | 7 |
| 10 | $B98DDB | houses in the trees, light blue | 206 | 17 | 18 | 10 | 6 |
| 11 | $B98E22 | forest | 101 | 18 | 19 | 11 | 15 |
| 12 | $B98E68 | cave with yellow rocks, one opponent | 224 | 19 | 26 | 13 | 6 |
| 13 | $B98EEC | deck of a ship: level 104 only | 104 | 21 | 28 | 12 | 1 |
| 13 | $B98FBB | not seen: the play had left it | 92 | 22 | 29 | 12 | 2 |

Common tiles, $B9906B: set $15, or in a room with flag $0400 of `$1E15` one of $16-$18 for the rooms of the list $B990C6 (210, 108, 211) and $19 for any other; then 4; 6 if the level's list of steps is $81E7; $14.

## Formats
### Packed tiles
13 blocks. $B8982F (A = bank, Y = address) unpacks to $7E79FC; X = number of bytes. The unpacker lies in bank $B8, but only this area uses it.

- 64 words (128 bytes): the dictionary. Behind it the commands:

| command byte | then | output |
|---|---|---|
| 0 | | end |
| $01-$3F | that many bytes | the same bytes |
| $40 + n | 1 byte | the byte n times |
| $80 + n | 1 word, low byte first | n bytes from the output itself, beginning at this place counted from the start of the output. One byte after the other, so it may read what it has just written |
| $C0 + n | | word n of the dictionary, low byte first |

n = 0 would mean 65536 times for a run and 256 for a copy; no block has it. Nothing says how long a packed block is.
The tiles that come out are 8 x 8 with 4 bits for a pixel as the picture chip has them.

| block | packed | unpacked |
|---|---|---|
| $C88164 | 20829 | 22624 |
| $D58FC0 | 22289 | 27968 |
| $D80000 | 28094 | 32320 |
| $DC0000 | 24374 | 28064 |
| $DD9CCE | 20419 | 25216 |
| $E31180 | 29307 | 32480 |
| $E417F0 | 18525 | 23392 |
| $E50000 | 20089 | 24704 |
| $E73BDE | 17493 | 20000 |
| $EB0000 | 23190 | 29056 |
| $F10000 | 15632 | 19136 |
| $FA2E9E | 24625 | 27296 |
| $FA912F | 15678 | 17152 |

`tools/unpack.py` unpacks them (`--all`, `--set n`, an address). Checked against the console: tools/lua/unpack_probe.lua prints a CRC-32 of the buffer after each call in Mesen2;
`tools/unpack.py --check` over 15 levels: 13 different blocks compared, 0 differ, none of the ROM's not seen.

### Sets of tiles, $B9A994
30 word offsets (from $B9A994), then lists, up to $B9AC8E. An entry has 7 bytes: bank (0 ends the list), address (word), VRAM word address (word; bit 15: the block is packed), bytes to send (word).
**The size is often more than the block has** (set 1 sends 30,720 bytes of 27,968; also 2, 5, 7, 8, 9, 11, 12, 26, 27; numbers of sets here are decimal): what lies behind in the buffer goes along, from an earlier level or 0.
So VRAM in unused places depends on what was played before. Set 14 has no packed entry: $B98D06 unpacks $E73BDE before, and the set takes 32 + 23,872 bytes from the buffer.

### Sets of registers, $B9A50E
23 word offsets (from $B9A50E), then lists, up to $B9A923: a word = register; bit 15 set: two bytes follow, for it and the next register; else one byte. A register 0 ends the list. `$1B15` = the set.

### Mixing of colours, $B9D7AE
230 * 4 bytes by level: CGADSUB, a colour (word, red in the low 5 bits) for the fixed colour, 0.

### Palettes
$B99A14-$B9A4DB and further on in $B9; pieces of 8 bytes, 4 colours. $B999F1: A = address, X = how many pieces, Y = first colour.

### The byte that clears maps
$B999CA fills $800 bytes of VRAM by DMA from a fixed address, $B999D7: that is the low byte of a `#$0800` in the routine itself. Moving the code would break it.

## Sprites, $BBA772-$BBB153
### Pictures
`$0D11,x` is an offset in the table $BBCC9C: 2749 entries of 4 bytes, up to $BBF78F (zeros behind): address, bank, a number that is added to the object's layer (0 or 4). A picture:

| offset | |
|---|---|
| 0 | number of sprites of 16 x 16 |
| 1, 2 | number of sprites of 8 x 8, their first tile |
| 3, 4 | the same for a second lot |
| 5 | tiles to load (32 bytes each) |
| 6 | where the second part of them goes, in tiles |
| 7 | low 4 bits: tiles in the second part |
| 8.. | x, y for each sprite, large ones first; then the tiles |

The first 35 pictures (offsets below $8C) have a head of 5 bytes and no tiles: theirs are always in VRAM. The place of the object is about x = $80, y = $80 of these bytes. Large sprites take tiles 0, 2, .. $E, then $20, ...;
for small ones the number in the head is added to the low byte.

### Drawing
$BBA849 goes through the 26 objects in the order of the list `$0AB1`. For each: which picture (the wanted one, or, if `$170D` has reached the limit `$3C`, the one that is loaded), `$0A7D` = layer + number of the picture,
outside of the picture -> next, sprites to the buffer, tiles into the queue `$170F`. It is shown when its place on the screen, counted as `SpriteX`, `SpriteY` in
the C (before the $80 are taken off), is within y -$90 to $9F, x -$30 to $12F; for 23 large pictures ($2670-$26CB) y to $BF, x -$58 to $157.
A queue entry has 4 words: bytes, VRAM word address (first tile * 16), address, bank with $FF00; a bank without bit 15 ends it. The NMI sends it (area levelrun).
$BBA772 draws one object at a given place in 1/16 pixels, never flipped.

When all 128 sprites are used the frame ends early with brightness 7: the picture flickers darker. That can only be meant for the makers. It is in the finished game (read; not seen).

## Boxes, $BBA4C8-$BBA771
A box has 4 words: x, y of its corner from the object's place (y counts downwards), width, height. $BB8000: a word for each picture, the address of its box in $BB; 388 different boxes from $BB9800 on.
$BBA428: 20 more, picked by number; $BBA534: 6 more, used by address.

| routine | |
|---|---|
| $BBA4D5, $BBA4C8 | the box of the current object (`$82`) to `$A6` left, `$A8` top, `$AA` right, `$AC` bottom, turned by the flips |
| $BBA574, $BBA64A | does the Kong that is played touch it? A = mask for `$11A1`. Carry = yes. If the other Kong is found first the answer is no |
| $BBA58D, $BBA663 | does any object from $1C down to 2? X and `$88` = which |

Edges that are equal touch. Compared is the sign of the difference.

## Tables by level in $BC
| table | what | ends because |
|---|---|---|
| $BC8000 | 230 words -> zones of the camera: x from, lowest y, highest y, a flag (bit 0: the pair of speeds, $BCB0C1), 8 bytes each, $FFFF ends. 1 to 57 zones. The 2 words before a list are given out by $BCB062, probably how far left and right the camera goes | $BC81CC, palettes of sprites |
| $BCBACA | 256 bytes: which level a room belongs to | code follows |
| $BCBF20 | 230 * 2 words: x, y where the level starts ($B88425, area rest) | $BCC2B8 |
| $BCC2B8 | 256 bytes: how many percent a level counts; 34 are not 0, the sum is 101 | $BCC3B8 |
| $BCBA77 | 23 * 3 bytes: level, place, place: ways that a finished level opens besides its own | 0 |
| $BCF35A | 13 words by picture of the map (`$02`, 0-12) -> pairs of places that can have a way, 0 ends | the first list, $BCF374; the last list ends at $BCF412 |
| $BCF412 | 13 words by picture of the map, too -> lists; read at $80E4EB (area screens) | the first list, $BCF42C |
| $BCF47B, $BCF57B, $BCF67B | picture of the map (0-12), x, y of each place, 256 bytes each. $80E1EB sets `$02` from the first | the next one |
| $BCBD20 | 256 words, -255 * sin | $BCBF20 |

$BCB079 limits the height of the camera to the zone that the current object's x is in.

## Between levels
- `$0583` + level: bit 0 finished, bit 7 by the second Kong, bits 1.. ($BCB922 with A = 1..): probably bonus rooms that were found.
- $7EF9FC + level: the room where the level is entered next; $7EFAFC + level: who finished it first (1, 2).
- $7EFC00 + 4 * place: up to 4 places it has a way to. $7EFBFC (4) and $7EFC00 (4, the entry of place 0): the ways the last level opened; $BCF15C draws these dot by dot, one dot every 8 frames.
- $BCBBCA / $BCBBDF: which things of a level's list are gone, kept while a bonus room is played: 1 bit each in `$1A2B`, 1 byte each in `$192B`.
These are copied to the battery memory by bank $B8.

## The way of the Kong behind
`$1815`, `$1855`, `$1895`, `$18D5`: x, y, flags, state, a ring of 32 words each; `$1811` read, `$1813` written. When the two change places $BCB882 fills 16 entries with a straight line from one to the other.

## Animations of the screens, $BCC3B8
39 scripts (docs/dispatch.md calls them sequences) for the intro, the map, Cranky, Funky, Candy, the ending. `$1105,x` = number * 2. A record has 4 words: a routine, when to call it (0 never, 1 when the record begins, 2 in each frame),
frames, picture. Frames $FFFE: from the beginning; $FFFF: go on with the animation in the fourth word. If the first record has 0 frames, the script is a list of pictures and `$116D,x` the number of the one shown.
37 small routines are called from there: jumps, landings, sounds.

## Bugs of the original (kept in the C)
- $B9A4DC, $B9A924 save the data bank after they have changed it (`phk phk plb ... plb`): it stays $B9.
- $BBA918: a picture without tiles of its own that is drawn upside down is read with the long head, 3 bytes too far.
- $BBA772 with a full table goes on with a place in the middle of the picture and loads wrong tiles.
- When the table is full in $BBA849 at the start of an object, the queue is not emptied for the next frame.
- The six drawing routines: when the tile number of a large sprite runs over the end of all 16 bits, the next one stands 1 lower (carry). It needs palette 7, highest priority, both flips and the last tiles
  at once; whether any object has that nobody looked at.
- $BCB922 turns a bit into its place with `rol` without clearing the carry: with a carry the bit below is set, too. The caller $B88657 comes with the carry that $BCB9A9 leaves, 0 in all known cases.
- $B98D9A writes a word to $4334 and so clears the byte behind.
- $BCEFCA leaves the data bank at $80 whatever its caller had (`pea $80BC; plb ... plb`). All callers come with $80. (The C gave back the caller's bank until 2026-12-25; found by an invented call.)
- $8AB44F takes the place of a sample's entry as $89FF00 + 3 * number with 16 bits: from number 86 on that is behind the end of bank $89, in the low half of bank $8A, which is memory and registers. The table has 70 entries and the lists name 0-69.

## The makers' leftovers
Code for the people who made the game. **Nothing reaches any of it**: no `jsr`, `jsl`, `jmp` or `jml` of the listing names one of these addresses from outside, no table of
cfg/jump_tables.txt and no list of steps holds one, and no play, recording or run of the emulator has run an instruction of them (`?` in src/). docs/dispatch.md came to the same.
They are in C all the same, each with a NATIVE line, and were compared with the original's code in invented calls (below, "Read, not run").

| routine | C | does |
|---|---|---|
| $B9870A | unused_song_4 | an entry for the table of songs by level, song 4; the table does not name it |
| $B986FC | song_of_level_0 | the table's entry for song $11. Only level 0 has it, and $8082B3 turns level 0 into 22 before anything is loaded |
| $B9916D, $B991A2 | unused_sound_player, unused_play_chosen_song | a player of songs by the first pad: L and R choose one of 27 (`$1E3D`, round), B plays it. Song 10 is refused |
| $B9930A | unused_draw_far_layer | as $B992B2 (look 9), for a map that is not wide, and to VRAM $5800 |
| $BBA623 | touches_played_kong_boxes | as $BBA64A with two boxes, one for each Kong |
| $BBA6EF-$BBA771 | box_address, pictures_with_same_box, tiles_of_picture, box_to_scratch | only the displays below use them |
| $BCB14A | unused_show_object | numbers about the first Kong as sprites: its picture; four words of the sound's memory ($16, $04, $18, $06: directory and samples, kept and now); the direction from the first Kong to the second; camera x, y and level; the box of the picture as a blinking frame of four corners and as four numbers; the tiles the picture loads; the name of the box and a number of two digits |
| $BCB27C | unused_show_zones | the zones of the level's camera as two marks each (lowest and highest y at the zone's left edge), the current one blinking; camera, level, the distance from the level's upper edge, and x, lowest and highest y of the current zone as numbers. The rest of the buffer of sprites is put below the picture |
| $BCB4B6 | unused_edit_boxes | probably a step of a level: the directions move the first Kong (8 pixels with Y); with B or X held they change the box of its picture (corner, with B the size); L and R go through the pictures (Y: in every frame, A: four at a time), Select turns the Kong round. Start loads the level whose number Up and Down have counted ($BFBF77), or without a change goes on to the next step |
| $BCB050, $BCB112, $BCB268, $BCB30C, $BCB331, $BCB5B3-$BCB790 | unused_nothing ... unused_draw_corner (c/loader_makers.c) | their parts: an empty routine for Start held, the start of a display (the 32 bytes of high bits cleared, first sprite), a letter's tile (font from tile $18F + the letter, small letters as capitals), camera and level, a zone's marks, the moves, the changes of a box, the frame and its corners |

What they show about the makers' data:
- **The boxes had names.** A box's eight bytes were followed by a name (letters, the last one with bit 7 set) and a byte with a number. In the cartridge only the first box, $BB9800, still has
  them: `blank` and 0, six bytes; all others follow each other at 8 bytes, so unused_show_object would show the next box's bytes as letters. $BCB3EE-$BCB4B5 (200 bytes) is the table of
  the numbers 0-99 as one or two letters for the same display (the last letter with bit 7; a single digit is followed by 0).
- **The boxes were changed in place.** $BCB5C8-$BCB643 add or take 1 from a word of the box in bank $BB. On the cartridge that is ROM and the store does nothing; the makers' machine
  probably had memory there. The C makes the same store; the check does not see such stores (below).
- Slips in them, kept: unused_show_zones loads the number of the current zone and never shows it ($BCB2D3-$BCB2D9: X and A are loaded again at once); unused_show_camera loads the
  place $0C04 and forgets it ($BCB318); a zone's mark whose x is in the picture and whose y is not leaves its x in the next free sprite; the corners' places are stored as words one
  byte apart, so one byte more than the eight is written ($5C).
- unused_show_zones would not end if the display used more than the 128 sprites: it fills from the next free sprite to $0400 in steps of 4 and passes all of the memory otherwise.

**$BCACA2-$BCB04F** (942 bytes, 411 instructions with the two routines of bank $BD that they call) is code of the same kind. Until 2026-12-25 it was data in src/ (nothing reaches it, so no table and
no play gave an entry); cfg/entries.d/loader.txt has five entries for it now, which take effect with the next `make disasm`. In C since then (c/loader_makers.c, 29 routines):

| routine | C | does |
|---|---|---|
| $BCACA2 | unused_place_things | the **second** pad moves a thing of type 3 by a pixel a frame and has its place written into the level's list of objects ($BDF69F x, $BDF6AA y: stores into bank $BD, the ROM); L and R choose the slot before or behind that has the type (`$1E4B`, slots 0-$32, round). Type 3 is the makers' test object (c/things_effect.c): the chosen one blinks, and $80A1CE draws four corners round it |
| $BCACE9 | unused_sound_tester | the second pad: A held plays song `$1B3F` (0-$1A; not song 10; after it, how far the samples reach is noted in a table by song at $0110, the lower end of the stack's page, and NMI and pads are switched on), B plays effect `$1B3D` (0-$76) twice on voice 5; L and R change the effect, Up and Down the song |
| $BCAD3D, $BCAD4F | unused_clear_times, unused_note_time | a list of times at $7E7A00 (in the buffer of unpacked tiles): emptied; the frames since the last entry added and FrameCount set to 0. Not even the tester calls them: it calls the two empty routines in front of them ($BCAD3C, $BCAD4E), so they were probably taken out |
| $BCAE72 | unused_edit_zones | probably a step of a level, as unused_edit_boxes: the first pad moves the camera (8 pixels with Y); with A held, Left and Right change the current zone's x by 2; with B, Up and Down its third word, with X its second word, by 1 (stores into the table in bank $BC: the ROM); L and R go to the zone before and the next. Start loads the level again (list of steps $81E3, or $81E7 when Up or Down changed the level's number) |
| $BCADCF-$BCAE71, $BCAF49-$BCB04F | unused_choose_before ... unused_zone_next | their parts |

Slips in them, kept: the tester's choice is made the wrong way round and comes out right (in every frame the number goes one up unless L was pressed and one down unless R was, so both cancel
while nothing is pressed); the camera stops at the upper and the left edge without noting a direction, at the others it does not stop.

**How they were checked.** tools/ccheck.py refuses invented calls that leave the listing's instructions, so for these routines a wrapper (build/scratch/fin_loader/cc2.py) adds the 411 to the
listing's; after the lead's `make disasm` plain `tools/ccheck.py loader_makers` does the same. Level 104, seed 2, forced calls: 0 FAIL, 951 of 976 instructions of the file run in compared calls.
**Stores into the ROM are not seen by the check** (the bus drops them on both sides). So the routines whose only effect is such a store (the zones' three, the boxes' four, the movers' note in
the list) were also run in a copy of the program in which a store into the ROM leaves a trace in memory: 14 routines, 0 FAIL, 361 of 361 instructions; faults planted in that copy (a zone's
word, a box's step, the check for 0) all gave FAIL.

## Read, not run (2026-12-25)
Instructions inside NATIVE routines that no compared call has run, after all runs (15 + 16):
- $B986FC-$B986FF (2), $B9870A-$B9870D (2), $B99175 (1), $B991AA-$B991B7 (5), $BCACFC (1), $BCAD63-$BCAD85 (15): they start a song. No real call exists (nothing reaches them), and an invented
  call ends in the talk with the sound CPU, which the check holds back ("no return" at $8AB52A, $8AB209). Read against the listing; play_song itself is compared in real calls.
- $BCF09D-$BCF0A3 (5): a picture list's entry with "when" 2. No place 0-$1FF of the two lists that scripts $3E and $40 use has it (computed over the ROM), so no state reaches it.
Planted faults: 55 in copies (build/scratch/fin_loader/plant.txt), 46 found by the short check of the routine. Of the other 9, five were found with more: two in the display's clearing of
the 32 high bytes (they are 0 in every state) once a hook filled them, the slot chooser's wrap once a hook put the only thing of type 3 into the last slot, two in the zones' stores with the
trace. **Never found: 4**: three in the song starters above (never compared), and the old line of upload_samples (an invented list with sample 90 is refused by send_block's ASSUME with the old
line, and compared and equal with the new one: the fix is shown right, the old line not shown wrong; the faults' hunt of the lead saw it FAIL with its own state).
Until the listing has the new code, `tools/test.py --only c-loader` gives NODATA for the 29 routines of $BCACA2-$BCB04F (45 NODATA of 173; 0 FAIL).

## Not in C
- Inside of a larger C function, without a line of their own, compared as part of it: the 73 routines that the three level tables name and what they share ($B9859E ... $B993BA), $BBA845, $BBA918 and the
  six drawing routines $BBAAC4-$BBAFAD (on a full table these throw away the return address of their caller, so they cannot be entered alone), $BCB9F4-$BCBA24, $BCBC73, $BCBC87, $BCBCCF, $BCF0D9.

## Open
- What the flag $0400 of `$1E15` means for sure (bonus room?), and the names of the places.
- Whether the table of sprites is ever full in real play.
- Scripts $3E and $40, the two lists of pictures: only $3A and $3C go on with them, and no constant found in banks $80 and $BC starts those. Probably left over. Compared with invented states only.
- Whether an object ever has all the attribute bits that the carry of the drawing routines needs (see the bugs). The limit of the queue, `$3C`, is settled: five writers, $2C, $1C or $14.

## Repeat with the check that aims at limits (lead, 2026-12-24)
Rooms 8, 22, 57, 92, 104, 191 and the recordings candy and ending with the listing's limits (`tools/ccheck.py loader ... -v`): 0 FAIL, 2635 of 2685 instructions run in compared calls. The other 50 were read against the listing and are right: $BBA915, $BCF213-$BCF228 (bend at place $73),
$B98775, $BCF08F-$BCF0C4 (a list of pictures with a routine, or that goes on to another animation), $BCD370, $BCE128-$BCE143, $BCEE78-$BCEE94. The limits it did not meet exactly were compared by hand as well.

## Counted over the whole banks (lead, 2026-12-24, 20:55)
"2635 of 2685" above leaves out what lies behind the tables of each level's look: nobody saw which entries never ran. Counted with `tools/ccheck.py --cover` over every instruction, after the rooms 13, 2, 7, 18, 19, 24, 10, 54, 49, 34, 62, 166, 36, 39, 43, 46, 191, 97, 96, 65,
53, 98, 84, 206, 101, 224, 104, 92, 76 (one for each look), 12, 15, 111 (storm) and 1, 0 FAIL:

| bank | instructions | compared | not |
|---|---|---|---|
| $B9 | 1536 | 1470 | 66: $B9930A and $B9916D (a player of sounds) are named nowhere in the listing or its tables; song entries $B986FC (level 0 only) and $B9870A (no level) |
| $BB | 1568 | 1530 | 38: eleven ends of three or four instructions for a full table of sprites (the way `room_for` gives false in c/loader_sprite.c). Measured again at 22:35 with the recordings candy and ending and rooms 8 and 104: still 38; the table was never full. Read against the listing: the sum of 8 bits is not negative, the return address is thrown away, $BBAA37 follows; the C gives false to its callers, the same |
| $BC | 1856 | 1237 | 619, measured at 22:35 with the recordings candy and ending and rooms 8 and 104 added: 591 are the makers' own displays $BCB112 and $BCB4B6, which nothing calls and which are not in C, 1 the `rts` at $BCB050; the other 27 were read against the listing and agree: $BCF09D-$BCF0A3 and $BCF0BD-$BCF0CD (a list of pictures with a routine, or one that goes on), $BCF260-$BCF26F (a new way on the map that grows: its age is the frame count / 8 less the delay; 0 or less draws nothing), $BCF2FB-$BCF301 (a way shorter than $20: 2 dots), $BCF323 (not more dots than the age) |

## The sender of blocks, 2026-12-24, 22:35
`tools/ccheck.py loader --replays candy,ending` and `--levels 8,104 --seeds 61` with the check published at 21:28 gave FAIL for SendBlockWithHead ($8AB4EB) and the two loaders of samples ($B99023, $B99027), in invented calls only.
Three causes, none in what the game does:
- an invented block that lies in the stack page ($00:0008 with $CA60 bytes; $87:FD64 with $14EF bytes, which runs on into $88:01F6): the C leaves other bytes below the stack's pointer than the original;
- an invented block over the registers ($B8:171E with $3001 bytes): the byte at $213C is the beam's place, which depends on time, and the C takes none;
- `ASSUME(song < 28)` stood in the NATIVE line of $8AB414 only, so a call from other C (LoadSongSamples) with an invented song went past it. It is in the function now, as for $8AB1CB.
`send_block` refuses such blocks now (`reaches_stack_or_registers`, c/sound.c). The reason: all six callers of $8AB504 and $8AB4EB are in $8AB133-$8AB4E5 and send the driver, the effects, songs and samples out of the ROM,
the four bytes at $0008 and the table at $7E7000. After it: recordings `42 PASS, 62 FORCED, 6 WEAK, 0 FAIL, 7 NODATA of 117 routines; 2645 of 2685 instructions run`, rooms `33 PASS, 71 FORCED, 6 WEAK, 0 FAIL, 7 NODATA; 2615 of 2685`.
