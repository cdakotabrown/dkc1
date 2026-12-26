# Things: what lies, stands, flies and shoots in the levels, and the helpers of all of them
Range $BFC5A5-$BFFDC7. C: c/things_*.c, c/things.h. Names: cfg/labels.d/things.txt, cfg/ram.d/things.txt. Fields of an object (OBJ_...): docs/objects.md. Numbers with $ are hexadecimal, levels are decimal.
Everything here is read from the code unless a check is named. Types have no names in the ROM; the words used here are descriptions.

## Parts
| file | what |
|---|---|
| things_sound.c | sounds by voice, the sound of a defeat, cheers, random numbers, bananas on the count |
| things_move.c | the movements by number, moving with the ground |
| things_touch.c | who hurts whom |
| things_enemy.c | types $05 $06 $10 $18 $19 $1A $20 $29 $2F |
| things_pickup.c | $15 $16 $41 $42 |
| things_barrel.c | $22 $23 $24 $26 $27, $2B $2C $2D $35 |
| things_cannon.c | $38 |
| things_tyre.c | $1B-$1F, $21 |
| things_platform.c | $39 $3D $47 |
| things_rope.c | $30 $31 |
| things_animal.c | $09-$0C |
| things_exit.c | $11 $12 $13 |
| things_effect.c | $07 $08 $0F $17 $32 $33 $37 $3A $3B $3C $40 $66 $67, a direction in 16ths |

A type's routine is entered through the table $BF817C with RTL; nothing of its registers is used afterwards.

## Movements ($BFF1ED, move_by_number)
A number selects one of 113 routines (table $BFF1F4; the first routine, $BFF2D6, follows it). Most objects keep the number in OBJ_STAGE. The numbers in use by the types of this range:

| number | what |
|---|---|
| 0, $1E-$54 | stands still |
| 1; $6F | walks to and fro around OBJ_OWN1, OBJ_OWN2 to each side; the same and jumps |
| 2; $6E | walks and turns at walls; the same after a wait |
| 3, 4; 5-8; 9-$D | hops; walks and jumps; bounces by a list ($BFF55E: speed, count, gravity, animation; 0 ends it) |
| $E-$1B; $1C, $66; $1D | flies up and down; both ways; on a circle around OBJ_OWN1, OBJ_OWN6 (angle OBJ_OWN2, radius OBJ_OWN4, high bytes) |
| $55-$64 | falls through everything; $64 after a defeat |
| $65 | walks with the ground only: pushed |
| $67; $68; $69 | swings; hops in the air; goes off and falls ($BFF85C, 17 words, $8000 ends it) |
| $6A, $6B, $6C, $6D, $70 | straight on; falls through the ground; in waves; by its speed; falls to the ground |

### Steps of a movement
Many movements jump through a table by OBJ_STEP, without a check. Two entries: $BFF2DF (movement 1), $F378 (3), $F4B3 (9-$D), $F59A ($E-$1B), $F5BD ($1C), $F6A1 ($1D), $F6EE ($66), $F720 ($67), $F7FE ($68), $F9A8 ($6C), $FA19 ($6F). Three: $F3CE (4). Nine: $F84A ($69). Nothing gets past the end. Read in the listing, with a search of all that each type's routine can reach, and of all scripts of $B5:
- **The movements themselves.** Those with 2 entries raise OBJ_STEP once, from 0. 4 goes 0, 1, 2, 1, 2... $69: 1-4 go to 0, 5-8 upwards to 8, where it stays.
- **At the start.** $B58052 does not clear OBJ_STEP, so a slot keeps what the last object left there ($38 leaves numbers like $C948). But every script with one of these movements in OBJ_STAGE sets it: to 0, or to 1-4 for $69 (type $39). Without it are only: $A5BD and $B937 (type $39, parts of other scripts that add it; placed nowhere themselves), and scripts of types that do not run a movement by OBJ_STAGE: $30, $57, $6C, and $71 in state 4.
- **Another movement later.** No type that moves by OBJ_STAGE changes it, but for $58 ($B6AE10: $69 together with step 8) and $77 (only 0 and $6D, which have no steps). $4B, $45, $51, $6C and $70 from state 5 on use OBJ_STAGE for something else; the states 0, 1, 3, 6 of $70 that move do not write it. The animations that set it ($19A, $1A8-$1B2) are started only by $70 in its other states.
- **Another step from outside.** $BFEADC (type $39, state 3) sets 5: its scripts all have $69. $B6CB6A, $B6CB7C and the list at $B6EB7A write to a $6C, which has no movement. $B6DDB7 ($70, state 7) goes on with $6D and $70, without steps.
- **By a fixed number** only $64, $65, $6B, $6D, $70 are asked for (without steps), and $1C and $6A by ropes in states that nothing sets.
Not covered: $04 takes the number from OBJ_STATE; no script and no code makes a $04. $21 and state 4 of $1D take the number from OBJ_STAGE and have no user ("Not reached").

### The carry of a movement
Only two callers go on with the carry after $BFF1ED: $BFEECA and $BFEED6, the states 2 and 3 of a rope ("Not reached"). $BFEF83 hands it through $809BAE (which Kong) to the question for the rope's gap ($B6FCCA),
which gives it back as its answer for a rope without a gap (OBJ_OWN6 = 0). But $809BAE leaves the carry alone only while ActiveKong is 0; with 1 or 2 its `cmp #$0003` and `asl` clear it, so in a level the
carry of a movement, like that of $BFAFE4 in the states 1 and 4, decides nothing: a rope without a gap is always felt. (The movement $1C also writes the middle of its way into OBJ_OWN6, which the rope reads as
the number of its gaps: state 2 could not work.) The C gives the carry for every movement all the same, so that the comparison of move_by_number covers it. Which instruction sets it last, read in each routine to its `rts`:

| movement | the carry afterwards |
|---|---|
| 0, $1E-$54; the first step of 1, 3, 9-$D, $E-$1C, $66, $68, $6C, $6F; $69 in the steps 0-5; $6E while it waits | 0: the `asl` of the number at $BFF1EF, or of OBJ_STEP |
| 1-8, $65, $6E, $6F, $70; 9-$D without a new entry of the list | as $BFFBE7 (move_with_ground) leaves it, compared without sign: on the way down 0 (`asl` of the shape at $BFFC9C, or `cmp #$FFFC` with less); upwards and inside of passable ground: ground >= place, from the `sbc ObjY` before the gap is stored ($BFFCE5, $BFFD0A, $BFFD25) |
| 9-$D with a new entry | 1 when the animation is the one that runs and is $E9 (`cmp #$00E9`); else what $BE80AF (start_animation) leaves |
| $E-$1C, $66 | of $BFB22E with 2: the sum of speed and the 32nd of the difference ($BFB249, $BFB25D); when that part is 0, the last bit shifted out, bit 4 of the difference's size |
| $1D, $67 | of the last sum at $BFF7C5: the middle's Y and the cosine's part |
| $55-$64, $68, $6A, $6B, $6D; $69 in step 8 | of $BFB0BE: the sum of the whole pixels in Y ($BFB100, $BFB114) |
| $69 in step 6 | of give_way: the sum of Y and the list's word ($BFF894); at the list's end the `cmp #$4000` of the flags; with a speed upwards what $BFB0BE left |
| $69 in step 7 | `cmp #$0480` at $BFF956 |
| $6C | of $BFAFE4 (step_x) |

So $1C leaves 0 in its first frame and the carry of $BFB22E afterwards, $6A always that of $BFB0BE. $BFB0BE and $BFB22E are in c/player_move.c; `step_both()` and `approach_y()` return their carry (docs/player.md).

## Contact
- A Kong or a thrown barrel writes OBJ_MESSAGE of what it hits: 1 a jump, a roll or a barrel's burst, 4 a jump that does not defeat, $20 something thrown. take_defeat ($BFC726) clears it and says whether it was 1 or $20.
- The other way round, a type asks each frame whether the played Kong touches its box, and writes message 1 into him (strike_kong, with stars, script $884B).

| routine | when the Kong is hurt |
|---|---|
| $BFC74B hurt_on_touch | always |
| $BFC768 hurt_unless_beaten | not while he rolls (KF_ROLLS) or comes out of a barrel (animation $17). If he is in the air (now or a frame ago) or falls off something (animation $16): only when the boxes overlap by 10 pixels or more from above |
| $BFC760 | the same, with a box by number |
| $BFC7C3 hurt_unless_from_barrel | rolling does not help; out of a barrel the 10 pixels count |

## Enemies
All: state 0 goes (movement OBJ_STAGE), state 1 falls out of the picture (no contact, speed up $0600, layer $F4, movement $64).

| type | places, levels | defeated by | states of its own |
|---|---|---|---|
| $05 | 880 in 90 | message 1, $20 | 2: waits until OBJ_OWN5 pixels inside the picture. 3: sits in object OBJ_OWN1 (bank $B6) |
| $19 | 1010 in 96 | 1, $20 | flies; rolling into it hurts |
| $1A | 376 in 45 | 1, $20 | rolling into it hurts; it then turns to the Kong, animation $0109 |
| $20 | 314 in 13 | nothing | flies |
| $29 | 186 in 21 | any message | gone when its y is negative (a hole) |
| $06 | 125 in 29 | all but 4 | 2: message 4 pushes it away; on ground of shape 6 or in the air that defeats it |
| $2F | 118 in 22 | all but 4 | 2, 3: begins; 4: message 4 throws it up, and from then on a jump or a roll defeats it (OBJ_PROOF) |
| $10 | 6 in 6 | any message: just gone | bounces; 1: for $30 pixels below the last bounce the ground does not count. 2: straight on |
| $18 | 60 in 55 | message breaks it | something to stand on, $14 to each side, $22 high. 2: broken. 3: in water |

$03 and $04 have no scripts: $03 shows an object, or lets it blink, for the makers (ShowOnly, set by nothing); $04 is an enemy whose OBJ_STATE is its movement.

## Pick-ups
- $15, a bunch (307 in 124 levels): on contact ten bananas ($BFD8DB), one every six frames, fly to the number and count there ($42); one outside of the picture counts at once. States 3-5, 6-8: from something that was opened, $F0 frames, blinking in the second half.
- $16, a letter (508 in 155 levels), animation $0105-$0108 = K, O, N, G = bits 3-0 of KongLetters. It is not shown once found. It makes $41 in the corner. With all four: KongLetters low byte $90, one more life ($B6A85D), the letters blink $40 frames and move to the lives.
- $41 states: 0 begins, 5 goes to its place (an eighth of the way each frame, at least half a pixel), 1 stays while LettersShown, 3 leaves upward, 2 and 4 drop in, 6 blinks, 7 waits, 8 to the lives.

## Barrels
$22 is of steel (never bursts), $23 the usual one, $24 bursts when it lands, $26 holds the other Kong (424 in 148 levels), $27 blows up. $25 is in bank $B6.

| state | |
|---|---|
| 0 | lies |
| 1, 6 | held by the Kong OBJ_OWN1, at OBJ_OWN2, OBJ_OWN3; 6 = before him |
| 2 | flies or rolls. OBJ_OWN5 frames without contact. Bursts at a wall (not $22); $24, $26, $27 also when they land or hit. $26 bursts when it leaves the picture, so that the Kong is not lost |
| 3 | $22 only: a Kong runs on it |
| 4 | $27 put down: $50 frames, trembles from $30 on, then blows up |
| 5 | $26: bursts at a touch |
| 7 | falls out of the picture |
| 8 | in the hand of an enemy of type $50 |
| 9 | becomes 0; set by nothing that was found |

Messages: $10 taken or put down, 8 let go, 4 held before himself, anything else: drops. OBJ_FLAGS $8000 = thrown by an enemy or lost: it hits the Kong instead of enemies, and goes for good.
$35, the blast: wanders with its speed, OBJ_OWN3 puffs, one each OBJ_OWN5 frames, at 8 places around (table $BFE32E, 8 pairs of words; the next routine follows at $BFE34E).
$2B, the glow over a $26 (OBJ_OWN1), goes when that has been touched or is no longer there.
$2C, hidden in the ground (739 in 103 levels): comes out when a Kong lands from $A0 pixels above it; with OBJ_OWN1 = 0 also when Kong 1 slaps the ground. What: table $BFE265, 22 scripts of bank $B5 (the routine of $2D follows at $BFE291): 0 a bunch, 1-4 the letters, 5-8 the pictures $014A-$014D, 9-15 $D1-$D6 (barrels), 16-18 one picture ($0141) in three colours, 19-20 $0117 (tyre), 21 a type $34. $B88296 changes the choice: a letter that has been found, and every eighth time, give another one.

## Shooting barrels
$38, 1452 places in 160 levels, 254 scripts. Fields: OBJ_OWN5 = angle for shooting (high byte), at rest (low); OBJ_OWN4 the angle now ($40 = right); OBJ_ANIM_SPEED how fast it turns; OBJ_OWN1, OBJ_OWN2 middle and ends of its course; OBJ_WANTED_X its speed; OBJ_STEP frames
until it shoots; OBJ_LAST_Y speed of the shot; OBJ_LAST_X goes to the Kong's OBJ_OWN1 and OBJ_OWN2 (flight without gravity, probably).

| OBJ_OWN3 | |
|---|---|
| $0001, $0002 | moves at once; moves when a Kong has got in. Either sets $0040 |
| $0004 | the other set of pictures; it waits for a button |
| $0008, $0010 | its course goes up and down; aslant |
| $0020 | with $0004: spins until a button is pressed, then shoots in the nearest of 8 directions |
| $0080 | a way out: OBJ_STEP = exit and level; OBJ_BONUS_NUMBER is marked as found |
| $0100, $0200 | GameFlags $10; all others wait while he is inside |
| $0400 | turns to and fro between the two angles until a button is pressed |
| $0800 | is gone after one shot |
| $1000, $2000 | not for Kong 1, not for Kong 2: not shown while that one is played |
| $4000 | button pressed while it was still turning |

States: 0 begins, 1 empty, 2 entered, 3 turns, 4 shoots, 5 waits $20 frames, 6 turns back; 8 spins, 9 waits for a button, 10 turns to and fro, 11 waits at each end; 7 does nothing.
Tables: $BFE4DB 16 words, how far the camera looks ahead, by the angle's upper four bits (the routine $BFE4FB follows); pictures $BED9B5, $BED9D5, 16 words each.

## Tyres
$1B (531 places), $1F (66): state 1 pressed down, 2 waits OBJ_OWN1 frames. The jump itself is the player's (KONG_TYRE bit 0). $1C (15) throws him up by itself: $0600, with B pressed in the last $28 frames $0900. Upside down (FLIP_Y) it throws him down.
$1D (76), $1E (3) can be pushed: a Kong who walks faster than it rolls gives it 1.5 times his speed. State 4 (script $AA7F: it moves by the number in OBJ_STAGE and throws a Kong who lands on its upper half up with $FA00) is not reached, see below.
Exception: in the rooms of level 7 (LevelLook 1) a Kong is not lifted at the places of $BFDD12 (4 records y, x from, x to; $8000 ends it).
$21 moves by the number in OBJ_STAGE and only pushes a Kong out of itself, upwards or downwards; not reached, see below.

## Platforms
$39 (581 in 52 levels): state 0 only there, 1 stands, 2 moves, 3 moves until a Kong stands on it, then OBJ_STEP = 5 and state 4. $3D and $47 cross the picture and share their tiles.
Whatever touches it with the box $BBA534, falls, and is less than 16 pixels deep in it, is put on top ($BFEBCF) and moves sideways with it. For a Kong that sets GameFlags 8 and PlatformBelow. OBJ_FLAGS $8000, $4000, $2000: stood on now, a frame ago, two frames ago; $2000 alone = he has just left: for 6 frames (OBJ_SMOOTHING) no Kong is lifted.

## Ropes
$30, upright (393 in 41 levels): state 1 hangs or slides around OBJ_OWN1 (OBJ_OWN2: left, right), 4 waits for a Kong and 5 then runs OBJ_OWN4 pixels at OBJ_OWN3. Sets TouchedRope; RopeList (8 words, made anew each frame) is for the drawing. States 2 and 3 are set by nothing.
$31, level (108 in 16 levels): state 1 swings with the clock, 3 hangs still until a Kong takes it. Its picture ($2670 on, 16 pictures 8 apart) says where it is and, by the tables $BF959E, $BF95BD (Kong 1), $BF95DC, $BF95FB (Kong 2), $1F bytes each, where he hangs.

## Not reached
Code of the range that nothing in the cartridge leads to. How that was looked for: all 1437 scripts of bank $B5 (build/scratch/things/scripts.py), every instruction that writes ObjType or ObjState
(build/scratch/things/statewr.py lists the 415 writes of ObjState with the origin of their index), the tables that hold types or scripts, and the animations of the types (build/scratch/things/animcalls.py).
Not looked at: writes through pointers that the disassembly does not name. So "not reached" is read, not proved by a run.

| what | would be reached by | why it is not |
|---|---|---|
| type $21, $BFDE2B (66 instructions) | a script with TYPE=$21, or a write of $21 to ObjType | no script has it. ObjType is written with the constants 0, 2, 3, 4, 6, 8, $A, $C, $E, $10, $12, $14, $16, $18, $1A, $1C, $44, $5B; from a script ($B583A2, $B583BD); from the table $B6F17B (types $16, $34, $15, $45, $23); and put back from ObjKeptType and $4E ($B8841A, $BF849F), which hold what ObjType was |
| type $2D, $BFE291 (2) | the same with $2D | the same |
| state 4 of $1D, $BFE016 (74) | script $AA7F (STATE=4), or its only user $AAA1; a write of 4 to a tyre's ObjState | the words $AA7F and $AAA1 are in no level list of $BD, no table of scripts and no instruction (the ROM has $AA7F 16 times and $AAA1 4 times: once in $AAA1 itself, else in data of pictures and sound, and once as part of an address at $81D7DD). The routine sets 1 and 3; its animations ($116, $118: $BED1D9, $BED1C3) set 0 and even ask for state 4, to go on with animation $119 |
| states 2 and 3 of a rope, $BFEEC7-$BFEEDE (8) | a script of type $30 with STATE 2 or 3, or a write | all 32 scripts of $30 have STATE=0; the routine sets 1 (OBJ_STAGE 0 or 1), 4 (OBJ_STAGE 2) and 5; its animation ($13E) only turns it round ($BEA8D3) |

Other objects write ObjState only of: the Kongs and the animal one rides ($B6F7EB, $B6F7F2: 1 or 4), new objects from fixed scripts, the holder of type $51 ($BFD9CC), and, in $B6, objects they made themselves and keep in OBJ_OWN1 or OBJ_OWN2 ($B6D1FB, $B6CD4F; probably: the pointers were not followed to every script).
In C all the same, compared in invented calls only: $21 (run_moving_tyre), $2D (run_waiting), state 4 of $1D, the rope's states 2 and 3. Those two go on with the carry that the movements $1C and $6A leave: "The carry of a movement".

## Animals
$09-$0C; made from crates and by the player's code, never by a list. State 0 stands, 1 ridden, 2 runs away, 7 waits at 0, 0; for $0C (water) 3 stays on the spot, 4 ridden, 6 swims away. $200 pixels from the Kong it is gone; $0C after $012C frames outside.
Kong and swimmer exchange palettes; OBJ_FLAGS $4000 + OBJ_KEPT_ATTR give it back when the new picture is loaded.

## Exits
OBJ_OWN1 = the level that follows. $11: the Kong is right of it. $12 (levels 46, 56, 204): the same for a Kong held by a type $51. $13: he stands within 8 pixels; its script is placed nowhere.

## Bugs and oddities of the original (kept)
- $BFDA27 `and $07` reads address $0007, where #$0007 was meant, probably (type $13).
- $BFEE2B works out where a Kong on a swinging rope is in every second frame, and does not store it.
- $BFEC06 asks "does the platform move sideways" with the bits of another speed, so the camera looks ahead only for some speeds.
- $BFDB16 subtracts without setting the carry; it comes from the step before.
- $BFEF83 (a rope asks for the Kong) takes the carry of the step before it as the answer for a rope without a gap, but $809BAE in between clears it whenever ActiveKong is 1 or 2: the answer is always "no gap". The rope's state 2
  would run the movement $1C, which keeps the middle of its way in OBJ_OWN6, the rope's number of gaps. Nothing sets the state.
- $BFC8C5: type $06 in the air: the number that was in A counts as the message.
- $BFE233 writes the kind into the new object also when there was no room for one (then into slot 0).
- $BFCBE0: type $0C on the spot takes the same bobbing speed in every odd frame.
- $BFDBC3: with CurObject below, a comparison with a negative number; only some of the 16 directions come out.
- $BFFC9F and others load a value and do not use it.

## What the C assumes
Each `ASSUME` keeps invented calls to what the game can do; a real call that breaks one is a failure of the check. Their kinds:
- **CurObject is a slot** (`here()`, `check_barrel()`, `check_mover()`: 0-$32, even; small objects to $72): the loops that call a type's routine ($BF8053, $BF80A5, $BF8161) set it from their counter.
- **The Kong is 2 or 4**: what $809BAA gives while ActiveKong is 1 or 2 (c/things_ext.h), and what the tests for contact with the played Kong leave in OtherObject.
- **A state is below the end of its table**: the comment names the table; the states come from the scripts and the routine itself ("Not reached" above for those that are in a table and never set).
- **A step is below the end of its table**: "Steps of a movement" above.
- **A field holds a slot** (the owner of a barrel, the group of a bunch, the sender of a message, the barrel under a glow, the home of a type $05): written by the other object with its own slot. For these the writer was not looked up one by one, except the owner of a barrel (the Kong's code and type $50).
- **LifeCounter** is 0, a slot or $FFFF (c/things_ext.h, with the reason); **the number of a hidden thing** is below 22 (the scripts give 0-$14); lists in ROM lie from $8000 on.

## Bytes that nothing was found to use
$BFC5A5-$C696 and $C6C5-$C706 (moving an object with the pad, by the makers, probably), $C7E0-$C7EA, $DA40-$DA4A, $DA6D-$DA8A, $DB42-$DB59, $DB5E-$DBC2, $DCBF-$DCCC, $EC9B-$ECC9, $FB1C-$FB1E, $FB37-$FB3B, $FDAF-$FDC7.

## What was checked, and how
Each routine: docs/coverage.md. State of 2026-12-24 22:35, on the files as published at 22:34 and the runtime published at 21:28. Commands and results: build/scratch/things/ (series.sh: m1-m4.txt; aimall.sh, aimmore.sh, carry.sh, final2.sh; plant2.py, plant3.py, plant4.py).
- **The series** (`tools/ccheck.py things` in 28 rooms and recordings and level 1, 26 routines alone in 8 rooms, `tools/playcheck.py`, `tools/replaycheck.py`): 0 FAIL; 72 PASS, 44 FORCED, 2 WEAK (new_wall, has_landed: they only answer),
  1 NODATA (gone_far_enough: only an answer, no real call; 17 of 17 instructions in invented calls); 7 of 7 plays and 64 of 64 recordings identical.
- **The aimed check**, a private addition to the runtime (build/things/rp/native6.c, function aim; not published): the routine of a type is called with an object of that type, in one of its states, with a message, a Kong
  near it, sometimes another object at its place, a rider, a holder; `NATIVE_AIM_TYPE`, `_STATE`, `_MSG`, `_STAGE`, `_ANIMAL` ask for one situation. Rooms 43, 54, 12, 24, 46, 7 over the whole area, the movements alone in 16 rooms, and 14 situations (among them a rope in the states 2 and 3, also with ActiveKong 0 and no gap): 0 FAIL.
  It found one fault of the C that the series had not (sound_of_letter, with a first tile that no letter has; repaired), and one in the carry of move_with_ground before it was published (compared with sign).
- **How much ran**: of the 5,408 instructions of the range, 5,393 in comparisons of the series and the aimed check on the final files. The other 15 are in C and only read beside the listing:
  $BFD110 (the second Kong lands on a steel keg: the other sound), $BFD1B2 (a steel keg held before him hits an enemy: the jump to what was compared), $BFD206 (ran in the series of 21:53, on the same file),
  $BFD8C6-$BFD8CD (a blinking bunch shows its picture again), $BFD93B (a banana that finds no slot), $BFDE84-$BFDE8F (type $21 pushes the Kong downwards), $BFE6AC (no slot for the smoke of a shot).
- **Lines of C** (`tools/ccov.py`, the published check alone, the series' rooms and two whole levels; of 22:03, not repeated after the carry and the rope's states came): 94 of 2,107 never ran in a comparison: animal 26, barrel 12, cannon 10, enemy 6, move 17, pickup 1, platform 3, rope 2, tyre 17, the others 0 (list: build/scratch/things/ccov.txt). The aimed check runs most of them; by instructions see above.
- **Limits on calculated distances** (how deep a Kong's feet are in a box: 10 pixels at $BFC7B8, 18 at $BFDF4E, 16 at $BFDD71, the doorway's square of 16, 4 at $BFD076) are met by the aimed check or by `--sweep`, not by plain invented calls.
- **Planted faults**, each in a copy: the predecessor's 13 once more on the published runtime with `--sweep` (plant3.py): 13 of 13 found, the doorway's `$11` for `$10` too. In the carry (plant4.py): four in c/things_move.c
  (the carry of the fraction left out, bit 3 for bit 4, > for >= twice) found; another movement in the rope's state 2 found; the carry turned round after the movement in the states 2 and 3 found with ActiveKong 0
  and no gap, and rightly not otherwise ("The carry of a movement"). 13 others (plant2.py, of 21:50): 11 found by the aimed check as it
  ran over the area; "a Kong lands on a steel keg from 4 pixels" and "a level rope begins to swing at $55" only when the situation was asked for (type $22, state 2, no message; state 3). So a limit in a state that needs
  several things at once is not found by the check as it runs by itself: that holds for every area.
- **Statements of this document looked up again in the listing**: the tables $BFE32E (8 pairs), $BFF85C (17 words, $8000 last), $BFE4DB (16 words), $BFE265 (22 words), $BFDD12 (4 records and the end), `and $07` at $BFDA27, $0600/$0900 of type $1C: as written.
- **Never equal in a comparison, and without meaning there**: `cmp #$8000` before `ror` ($BFD376, $BFDC14, $BFE320) only fetches the sign.
- `tools/results.py things`: 0 of 119, since move_by_number names the carry (22:16).
- **2026-12-25, finished**: every instruction of the range belongs to a routine with a NATIVE line (`tools/left.py`: in no C 0, comment 0; before 3 and 10). Lines added on what was only inside another routine or behind a jump:
  `cheer_on_keg` $BFD108 (a Kong lands on a steel keg: the sound, by which Kong), `barrel_held_before` $BFD198 and `barrel_held_by_enemy` $BFD1DD (states of a barrel), `begin_to_blink` $BFD89C and `blink` $BFD8AD
  (a bunch that goes: hidden every eighth frame, N says that it is over), `push_kong_out` $BFDE60 (type $21 pushes the Kong off), `make_smoke` $BFE6A1 (smoke of a shot; assumes the Kong inside is 2 or 4: its only
  caller $BFE68F comes from $BFE8F4, which leaves him in Y). Of the 15 read-only instructions above, 13 ran in comparisons now ($BFD110, $BFD1B2, $BFD206, $BFD8C6-CD, $BFDE84-8F, $BFE6AC); read only: $BFD93B-$BFD93C
  (no small slot for a banana: the C answers "none", carry set). Short runs, 0 FAIL; `tools/results.py things`: 0 of 126; `tools/test.py --only c-things`: PASS. Planted faults: 7 of 8 found
  (`push_kong_out` only with 2000 invented calls a frame); not found: `>` for `>=` at $78 in `blink` (49506 invented calls; shows only in the one frame when the picture is hidden). The series and the aimed check were not repeated (owed).
  The wrapper $BFF2D7 has its assumption on the step (`begins()`, "Steps of a movement"); the gap of a rope, the shortened way and the shot Kong are those of c/enemies2.h, no copies.
