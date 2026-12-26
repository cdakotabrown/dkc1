# Objects: what all things in a level share
C: c/objects*.c, c/objects.h. Names: cfg/ram.d/objects.txt, cfg/labels.d/objects.txt. Ranges: $BF8000-$BF835F, $BE, $B5, $BDF000-$BDFFFF. Tables and script formats: docs/dispatch.md.
Numbers with $ are hexadecimal. "Read" = from the code only; everything here is read unless a check is named.

## Slots
An object is an offset, 2 * slot, into arrays in bank 0 (`$82` = the one whose turn it is).

| offset | who | given out by |
|---|---|---|
| $02, $04 | the two Kongs | |
| $02-$1C | things and enemies that can be touched; the tests for contact ($BBA58D) only look here | $BDF3B7, searches from $02 |
| $1E-$32 | the rest with a picture | $BDF3D8 |
| $34-$72 | 32 small ones, without animation, tiles or contact | $BDF4B8 |

Slot 0 is never used: offset 0 means "none". Small ones have only the seven arrays of $74 bytes (place, attributes, type, state, two own values); all other arrays have $34 bytes,
so writing another field of a small object would hit the next array.

## Fields
Names in the C: OBJ_X(o) and so on, c/objects.h.

| address | bytes | name | meaning |
|---|---|---|---|
| $0B19, $0BC1 | $74 | ObjX, ObjY | place in pixels; y goes up |
| $0DB9, $0E21 | $34 | ObjFracX, ObjFracY | 1/65536 pixel, below them |
| $0E89, $0EF1 | $34 | ObjSpeedX, ObjSpeedY | 1/256 pixel in a frame. Gravity is an addition to ObjSpeedY: -$70 ($BFB174) or -$30 ($BFB18B), not below -$800 |
| $0F25, $0F8D | $34 | ObjWantedX, ObjWantedY | speed that the real one goes to, by a part of the difference in each frame ($BFB1DA, $BFB22E, $BFB268) |
| $123D | $34 | ObjPushX | added to ObjWantedX (slopes, wind) |
| $11D5 | $34 | ObjSmoothing | which part: table $BFB29E, 0-5 = 1/8, 1/16, 1/32, 1/64, 1/128, 1/256 (each entry falls through to the next), 6 = 1/4, 7 = 1/2, 8 = 3/64 |
| $0C35, $1631 | $34 | ObjGroundY, ObjGroundGap | height of the ground below; the ground minus ObjY: 0 stands, negative in the air |
| $1209 | $34 | ObjGroundShape | `$9C` of the ground routine ($818000) there; bits 0-2 slope, $20 and $40 decide whether a step up is a wall (area rest) |
| $12A5 | $34 | ObjTouches | low byte of this frame: bit 0 has ground below, 1 a wall, 2 ground at the side of it that can be passed. Bits 4-7 may be set by other objects; $BFA8E3 makes them bits 0-3 of the next frame and moves the low byte into the high one |
| $0D45 | $74 | ObjType | 0 = free, 1 and 2 the Kongs, else index of $BF817C |
| $1029, $152D, $1561 | $74, $34, $34 | ObjState, ObjStage, ObjStep | state; a state inside it, often the number of a movement for $BFF1ED; for movements 0 = begin |
| $0D11, $0AE5, $0CDD | $34 | ObjPicture, ObjLoaded, ObjDrawn | picture wanted, whose tiles are in VRAM, shown |
| $0B8D | $34 | ObjLayer | order from front to back, small = front. New ones get $EC |
| $0C69 | $74 | ObjAttr | as in the picture chip: $8000 $4000 flips, $3000 priority, $0E00 palette, $01FF first tile |
| $0E55 | $34 | ObjKeptAttr | ObjAttr as it was before it was held; valid while bit $4000 of ObjFlags is set ($BF8920, $BFCB28) |
| $1271 | $34 | ObjFlags | bit 14: held or ridden, ObjKeptAttr is valid. The Kongs (found by the area player): bit 15 = walks behind the other one, cleared before each frame of the Kong ($BF84B9), set by the states of the second; animations then take over the first one's from the way. Bit 0 is cleared by $BFC1E3 without left and right; nobody was found who sets it. Things: bit 15 and $6000 have other uses, not worked out |
| $11A1 | $34 | ObjContact | bits: which tests find it (mask of $BBA574-$BBA663). 0 = nobody touches it. Seen as masks: 1, 2, 3, $40, $43, $103. A Kong has $C1, $C0 when nothing can hurt it, $C3 on an animal |
| $109D | $34 | ObjProof | bit 0: a Kong who jumps on it is thrown back ($BFA7DD); bit 1: the same for a roll ($BE94C1) |
| $1595, $15C9 | $34 | ObjMessage, ObjSender | what was done to it, 0 = nothing: 1 defeated by a Kong (or has touched one), 4 a Kong bumped into it, 8 let go or thrown, $10, $20 hit by something thrown, $40, $80. The receiver clears it. ObjSender is only set with 4 and some 1 |
| $0DED | $34 | ObjOwner | slot of the object it belongs to; some types use it as a number |
| $15FD | $34 | ObjListPlace | number of its entry in the level's list; $8000 = made by another object; other negative = minus the number, for objects of a group (kind 5) |
| $12D9 | $34 | ObjBonusNumber | for MarkLevel ($BCB922) |
| $10D1, $1105, $1139, $116D | $34 | ObjAnimNumber, ObjAnimTime, ObjAnimSpeed, ObjAnimPlace | animation, below. ObjAnimPlace has a second use: for a Kong in the mine cart it says which picture of the rider is shown, 0-14 ($B69F99, $B6A132-$B6A17E, area enemies1). The wheels of the cart and platforms with lights use it for themselves, too |
| $1341, $130D | $34 | ObjEachFrame, ObjEachFrameBank | routine that the animation calls in every frame |
| $0FC1, $0FF5 | $34 | ObjLastX, ObjLastY | the Kongs: place in the last frame ($BFC3F6). Others: own use, often a target |
| $1665 | $34 | ObjKeptType | ObjType while the types are taken away ($BF847E, $B88417) |
| $1375, $13E9 | $74 | ObjOwn1, ObjOwn2 | each type's own use. Many movements: ObjOwn1 = x of the start, ObjOwn2 = how far left (high byte) and right (low byte) |
| $145D, $1491, $14C5, $14F9, $0EBD, $0F59 | $34 | ObjOwn3-ObjOwn8 | own use. Often: ObjOwn3 the full speed, ObjOwn6 y of the start |

The arrays from $1699 on are not objects': they have an entry for each of the two Kongs (index `$84` = 0 or 2; area player). The actors of the screens ($BCEFCA) use the same memory
in their own way: there $10D1 counts frames, $1105 is the animation that is wanted, $1139 the one that runs.

### The Kongs' own words
Two words each, by `$84` (0 or 2), from $1699 on. Found by the area player, who describes them (docs/player.md): $1699 flags, $16AD animation asked for, $16B9/$16BD target, $16CD, $16D5 protected, $16F5 slot of what it carries,
$16F9 gravity. $0512 (two words) = slot of the animal it rides, $0516 its type (9-$C).
ObjMessage of a Kong: 1 or $20 hit, $40 goes to state $19, $80 loses what it rides or carries. ObjWantedY: ropes and swimming.

## What an object holds
**Tiles.** $1A6F: 16 words, one for each lot of 32 sprite tiles (two rows of 16), with the slot of the owner. Only lots 4-14 are given out, from the last one down ($BDF35B one, $BDF300 several side by side).
The first tile of the lot is in the low 9 bits of ObjAttr, and that is all by which it is found again.
**Palettes.** 8 places. $1AD3 = address in bank $BC (0 = free), $1AE3 = how many use it. $BDF214 looks for the same one first and counts a user; else takes the first free place and puts the 15 colours into the queue at $1A8F
(16 entries, two words: address; bank and first colour), which the NMI empties. In dark levels (LevelFlags bit 4) the colours come from $7F2779 instead of $BC81CC, the same distance for all.

**Removing.** $BDF48B gives back palette, lot and slot. $BDF498 without the palette, $BDF49D only the slot, $BDF4A6 palette and slot but not the lot, $BDF460 the lot only when no other object has the same type (for the types
that share their tiles, command $94 of the scripts). They all mean the object in $82.

**Outside of the picture.** The tests differ in the room around it: $BDF7AE 32 pixels on all sides, $BDF7F6 128 at the sides, $BDF83E 192 at the sides and any height, $BDF721 also far above, $BDF773 not on the right, $BDF87D only where it is flying to.

## The level's list
$BD8000: 229 addresses, one for each level (117 different lists). An entry has 8 bytes: kind, x, y, and a word that depends on the kind; kind 0 ends the list. The longest list has 128 entries. That is why 16 bytes are enough for the marks of
what has been collected ($BCBC47). The entries stand sorted by x. $192B has a byte for each: 0 = may be made; else the slot of the object that was made from it (1 for events, $FF for groups).
ObjListPlace is the way back: number of the entry; negative number = belongs to a group; $8000 = made by another object.

Once per frame $BDF8C4 moves the place in the list ($A0) with the left side of the picture and looks at entries from there on, until one says that it is not reached. So each kind looks at x first.

| kind | entries | levels | what |
|---|---|---|---|
| 1 | 10356 | 194 | object with tiles, 32 pixels around the picture |
| 2 | 349 | 210 | without tiles |
| 3 | 12 | 6 | only while x is 20-32 pixels outside, so that nobody sees it appear |
| 4 | 178 | 22 | 84 pixels around |
| 5 | 358 | 103 | a group: the word is the address of a list of its own (its first entry is skipped). All come at once, with an invisible object of type $44; they go only when all of them are outside |
| 6 | 75 | 5 | also by height |
| 7 | 45 | 5 | without tiles, 192 pixels around |
| 8 | 112 | 35 | event: calls the word as a routine, once: $BDFD53-$BDFDCD set $1DF3 / $1DF5 (weather and light, area levelrun) |
| 9 | 15 | 15 | first entry of a level with several floors, below |
| 10 | 12 | 12 | sets the countdown $1E13 to the word, once |
| 11 | 12 | 12 | as 1, when the countdown has passed the word in front of the script |
| 12 | 108 | | only in groups: type $5B, which does nothing |
| 13 | 23 | 14 | with two lots of tiles; does not look at x at all |
| 14 | 0 | | slot from $1E on. No level has it |
| 15 | 936 | 15 | also by height, for the levels with several floors |
| 16 | 4 | 1 | without tiles, by height |

Counted from the ROM; levels = how many have at least one.

**Several floors** (kind 9): the word names a table of the passages between the floors, from below: floor below (first and last number of its entries), x, y, floor above. $1E03: numbers of the passages below and above the camera.
Near a passage the lists of both floors are searched ($A0 and $A2), until the camera leaves it; $BDFF00 decides by the side on which it left.

**Going back** ($BDF517, from $BDF4F4, $BDF503, $BDF4CF): an object outside clears its byte in $192B, so that it comes again. If its entry is near, it stays, because it would be made again at once.
With ShowOnly ($0535) = 2 every object goes in its next frame.

## Scripts that make objects ($B5)
Format: docs/dispatch.md. The ways in differ in the slot and in what is cleared before: $B5804C (slot from $02, one lot), $B58041 (three lots), $B58000 (no tiles), $B5802F / $B5801C (slot from $1E, with / without), $B58037 (small),
$B58052 (the slot is chosen already). Fields that a script does not write keep what the last object in that slot had; only a few are cleared: for $B58052 ObjPushX, ObjSmoothing, ObjMessage and ObjContact.
Command $94 lets objects of one type use the same tiles: the first one gets a lot and loads its picture, the others copy the attributes.

## Animations ($BE)
440 scripts, table $BE8572 (the word behind the last one belongs to the first script). ObjAnimTime counts down in 256ths of a frame by ObjAnimSpeed ($0100 = normal); at 0 or below the next step begins and adds its length. A step is a length (1-$7F) and a picture,
or a command from $80 on; format in docs/dispatch.md. Commands $85-$8C give the picture together with that of the animal the Kong rides or the barrel it carries, and the distance between the two.
Command $84 names a routine for each frame; it runs after every step, also while a picture stays.
Small objects use a simple interpreter ($BE83F1, $BE8414) that knows only steps and "go to", but also runs backwards when ObjAnimSpeed is negative.

### Steps
The routines between the scripts are what their steps call. `c/objects_kong_steps.c`: the Kongs and their animals ($BE88FA-$BEC1A0), `c/objects_steps.c`: things and enemies.
- Called once ($81): X = CurObject, bank $BE. When the routine has begun another animation, the old one is over.
- For each frame ($84, 39 routines): the carry and X are results. The carry goes through $BE80E1 to $BFA6E0, X is where $BE80D2 writes the state back.
- A Kong behind has other conditions than the one in front (bit 15 of ObjFlags): it copies what the way says ($1915-$1921), the one in front goes by its speed and the wanted speed.

**Steps without a PASS by a real call**: 33 of 229 (2026-12-24, late evening). Since the evening 12 more passed by real calls in the recordings of whole levels, bosses and travels (`build/scratch/objects/adapt.py replays ...`):
$BE8B0A, $BEB918, $BEE091, $BEE1F9, $BEE942, $BEEAE0, $BEEAF4, $BEEB36, $BEEE51, $BEEE5F, $BEEE66, $BEEEBF. $BE9936 is C now (below) and has real calls.
Left: $BE9E99 and $BED731 with real calls that changed nothing, and 31 that no play and no recording has met. For these 31 and $BED731 the calls were made as their scripts make them (`build/scratch/objects/aimsteps.py`: the object is a Kong, the second
one for the animations from $68 on, or an object that exists; X = CurObject; A = Y = ObjAnimPlace = AnimReturn = the place behind the call; ObjAnimNumber = the script; all other memory is a level's, rooms 1, 34, 62, 104):
about 30,000 calls each, of which 14,745 to 29,353 counted (for $BEBEEE, $BED731, $BEDCA8, $BEDF4F, which write one word, 1,744 to 6,010 changed something), 0 differences, every instruction run. That is a forced situation, not a play: it says that C and
original agree there, not that the game gets there.
Why no play gets there, as far as the listing says ("?" = that code was never seen running by anybody; "not found" = no constant in the code and no list starts it, a computed number is possible):

| animation | steps | started at | what leads there |
|---|---|---|---|
| $00A, $072 | $BE998B; $BEB4F3 | $808762, $B6A8C3, $B6D578; $BEA526 | probably: these places run, but the step at the end of the script was not reached in the time of a run |
| $011, $079 | $BE97CD | not found | |
| $012, $07A | $BE980D, $BE981C | $BE97D0 ? | only from $BE97CD, the step above |
| $016, $07E | $BE96D6, $BE96F7, $BE973A; $BEB6FF, $BEB720, $BE973A | $BF898A ? | probably a state of the Kongs that no run has entered (area player) |
| $01B | $BE9598 | $BEBB03 | |
| $032-$035, $09A-$09D | $BEBEEE, $BEBEF2 | $BF893D ?, $BFCD4B ? | probably getting on an animal, which no run has done |
| $0CB | $BEA9E1 | $BFFD8F | the second Kong's cheer at the goal; the first one's ($063, $BE8B0A) has run |
| $065, $0CD | $BEBA1B | $BFB921 ?, $BFC829 ?, $BFC8C0 ? | |
| $066, $0CE | $BE88FA | $BFA34C ? | |
| $0CC | $BEAEA1, $BEAEA9, $BEAED6, $BEAEE8, $BEAEEF, $BEAEF6 | $BFFDA9 | the second Kong's cheer over a boss; probably the recordings beat the bosses with the first |
| $0F0 | $BECE33 | $BFC92C ? | |
| $0F7; $0F8; $0F9 | $BEB966; $BEC864; $BEC34D | $BFC9D4 ?; not found; not found | |
| $0FA | $BEB97F | not found | |
| $13C | $BED731 | $BFF127 | one real call, which changed nothing |
| $149 | $BEDAD7 | $B6C216 | |
| $15F | $BEDCA8 | $B6998C ? | |
| $16A, $16B | $BEDF4F, $BEDF86 | lists of rooms 62, 63 (x 1584), 191, 192 (x 144), 222, 223 (x 216); $BEDF92 ?, $BEDF61 ? | |
| none | $BE9E99 | called by other steps | 34 real calls that changed nothing |

Open: a play that gets on an animal, one that ends a level and a boss with the second Kong, and the states with "?" (the part `play`).

**$BE9936** (the last step of the animations $10 and $78: hit, thrown back, lying) is `jsl $80812F; rtl`: a life is lost, a new screen begins with a new stack, and the `rtl` never runs. It is C of the kind GO (docs/frames.md):
`lose_life_step` pushes the return address as the `jsl` does and goes on at $80812F. The comparison ends at the entry of $80812F, where S and the three bytes above it must be the original's. 9 real calls in the series, 0 differences; a wrong
return address is found (36 differences). Since then the interpreter's calls that end there are compared, too; before they were "NOT COMPARED".

## A frame ($BF8000)
1. The range of the level in which the list makes objects ($BDF8AC). 2. The small objects ($34-$72). 3. The others in the order $02-$32, each by its type through table $BF817C. 4. The way for the Kong behind ($BFC392).
ObjectsWait ($1929) says who runs: 0 all; bit 15: nobody, and it counts up to 0; bit 1 (without 3 and 4): slots $02 and $04, types $17, $31, and $26 unless in state 0 or 5; bit 3: types with bit 7 in their word, but not the Kong who is played;
bit 4: only the Kong who is played and type $45.
The loop of bit 3 ($BF80D0) differs from the others in two things that a type's routine can see: CurObject is set before the type's word is asked, so it names also objects that do not run, and A at the routine's entry is the word read at the odd address $BF817D + 4 * type (the others: 4 * type).
The table has 121 types, each a routine in bank $BF and a word: bits 0-5 the value of the object when tiles run out ($30: is never removed), bit 7 as said. $BF8151 makes room: if no lot of tiles is free, the object from slot $06 on with the lowest value
is removed, of equal ones the first.

## What the checks see
`tools/ccheck.py` compares a routine only when no routine around it is being compared, so inner ones need a run of their own, by name: the kinds of the list without look_at_list and its callers, the group without kind 5, the events without kind 8,
the steps without the two interpreters. By real calls, 2026-12-24: all kinds that occur, the group, and ten of the twelve events (kind 11 and $BDFDAC, $BDFD98 again with the check of 21:28: PASS).
$BDFD9D and $BDFDA2 (weather 1 and 2) never had a real call: they stand at x 2281 and 2840 (rooms 36, 40, 148-150) and 21228 and 20249 (167, 168, 172, 173), where the random pads of the runs do not get; 20,736 invented calls each, 0 differences. Each is two instructions.
The limits of the kinds are compared in aimed calls (`build/scratch/objects/hooks/kinds.c` with `variant.py`: Y = an entry of the kind from any of the 229 lists, the camera and the range at each limit, one beside it and at random):
about 31,000 calls for each kind, 0 differences, 37 of 39 limits met exactly; a width moved by one ($128 of kind 3) is found (108 differences).
Kind 14 stands in no list, kind 12 only in groups, where it is a mark. Kind 9 is the head of 15 lists; its handler $BDFE51 was never called, since the search begins behind the head.
$BDFA83 (kind 1) is also entered with kind 6, which falls into it, and kind 11 ($BDF9C1).

**Planted faults** (one at a time in a copy, 2026-12-24). Found: the last lot of tiles, the width $1A8 of $BDFE53, the attributes of command $8E, the length of command $87, bit 7 of the type word, OBJ_OWN5 of $BED590, the limit $0280 of $BE9E6F; and moved by one: `<=` in $BDF7AE, $200 in $BDF721,
`< 6` in $BF8000, $28 in $BED1D9, $20 and $200 in $BEA596. In the evening, one in each file: the return address of $BE9936, OBJ_OWN5 of $BED6A0, `< 6` in $BF8000 (not found in rooms 46 and 56 alone; found in the series' eight rooms: 102 differences), the last palette place, the object of the scripts' fields; all found.
The limits that had rested on reading are compared in aimed calls now (`build/scratch/objects/variant.py` puts lines of C before the invented calls of a copy of the check; the lines are in `build/scratch/objects/hooks/`):
- $BDFFB5 and $BDFF00 (passages, rooms 33 and 62): the camera at each limit of a passage and one beside it; 29,634 comparisons, 0 differences; $140, $120 and the left edge moved by one are found, five of five.
- the conditions of command $83 (the script's place set to a condition): $BE851B and $BE84EE at their limits; -71 and $F0 moved by one either way are found. Not found, and without effect: the carry of $BE84EE at exactly $F0, which the next command sets anew ($BE813E-$BE8149).
  All other conditions the same way (`aimconds.py`), 34,319 comparisons, 0 differences. $BEEAB0 is named by no script and has no call.
- command $94 of the making scripts (the Kong's slots and the last slot $32): 14,378 comparisons, 0 differences; `< $32`, `< $36` and the other Kong's slot are found.
- no slot free (`hooks/full.c`): $BDF3E7 and $BDF4C7 compared, 132,478 comparisons, 0 differences; the group's member without a slot ($BDFC41) was not met there either.
Limits never met exactly in any run: 4 of 97 that a run has ever missed. $BDF5CD and $BDFBD5 compare the last x of a group with the camera's left edge when that is below 0 and from $FC00 on: equal only with an x from $FC00 on, and the largest x of all lists is $E01C. $BDF8FE and $BDF907 belong to kind 14, which no list has.
$BF80F5 (make room) has never run in play and hardly in invented calls, since every lot must be taken: compared in a copy of the check that fills the lots first, 3210 comparisons, 0 differences; `<=` instead of `<` was found there. Its 48 instructions were read one by one against `make_room()` again in the evening: they agree
(the pushes of CurKong and NewObject are restores that the C does not need; the carry is clear on both exits).

**ObjAnimPlace of a Kong is not always a place in a script.** For the checks it has to lie in $88E2-$EF56, where the 5686 steps of the 440 scripts are, or be 0-14 in a state that does not step the animation. The number comes from the mine cart and stays until an animation is started.
The states (each routine followed in the listing: none reaches $BE80E1 or $BE80D2 before a new animation is started): $0C, $0E, $1B, $1F, $24, $29, $2E, $33, $35, $3B, $3C, $3E, $3F, $47, $4E, $4F, $50, $51, $53, $56. State $0C is let through with any place: its routine is one `rtl`.
Met in play: $2E sits in it ($BF9821: the cart draws the Kong); $3B fallen out of the level ($BF9BA1: shakes and counts $60 frames), room 46 seed 93; $0E the Kong who waits $24 frames to take over ($BF8FE0; then $BE80A4 starts one), room 56 seed 93. By the listing $3F (fallen, bonus room) and $4E (to the sign room) can follow from the cart, too.

**Coverage** (`ccheck.py --cover` added up, `tools/left.py --area objects --cover build/objects/cover.bin build/objects/cover2.bin build/objects/cover3.bin`, 2026-12-24 23:53): of 5405 instructions of the range 5345 ran in a comparison: 4481 in routines with a NATIVE line, 864 behind jump tables.
60 did not (in the afternoon: 362). They were read against the listing, no difference found:
- 22 in routines with a NATIVE line: kind 14 ($BDF8F7, 18; no list has it), $BDF5CD (camera left of 0 and a group from $FC00 on), $BDFC41 (a group's member without a slot), $BE993A (the `rtl` behind the lost life: cannot run), $BED262 (cannot be reached: $1701 has just been cleared)
- 38 in no routine of ours: commands $8D ($B581A3, 23) and $91 ($B582A5, 11) of the scripts in $B5, which no script has; kinds 0 and 12 as entries of the table ($BDF8F4, $BDF8F6; 0 ends a list and 12 stands only in groups); the entry of condition $BEEAB0, which no script names
Lines of C (`tools/ccov.py`, rooms 7, 22, 34, 53, 84, 104, 190, 210 seed 2, six more with seed 7, the kinds in 16 rooms, 12 recordings): 60 of 1816 never run in a comparison there; by the instructions' coverage above, all but kind 14, the commands $8D and $91 of the making scripts and condition $EAB0 ran in the other runs.
- $BEC19F is one `rtl`.

**Slots of $FFFE.** In $BF8000-$BF835F X comes from loops ($06-$32, $02-$32, $34-$72) or is 4 * type, so DB = $BF meets no such slot. The interpreters and their steps run with DB = $BE, where the address wraps into the mirror of the RAM.

**CurKong at $BE80A4** (`ldy CurKong; sta KongAnim,y` with the caller's DB; 119 calls and jumps: 57 in $BE, 56 in $BF, 3 in $80, one each in $B5, $B6, $B8). All 32 instructions that write CurKong were looked at (2026-12-24).
29 take 2 from the slot of a Kong, or are meant to: constants ($BF84A7, $BF84AB, $BFC0BA with X = 2 and 4), the played Kong ($809BAA: $BFC39B, $B6F433, $B6F4AA, $8086CF), CurObject while a Kong is set up or turned into the other
one with `eor #6` ($808545, $808578, $8085D2, $808722, $808935, $B88360, $BFBBD8, $BFCA65, $BFCA97), a value saved before ($BF8144 and the `pla` at $BF8BC3, $BF9B43, $BF9CCB, $BFA291, $BFC0C0, $BFE8D2; their
partners $BF8BB9, $BF9B39, $BF9CC1 set X - 2 and $BFA28B OtherObject - 2, in routines of the Kongs' states where that is the other Kong: area player, not followed further here), and command $8D of the making scripts ($B581B3, $B581BF: NewObject - 2; never run, no script has it).
Three take it from a field: $BFBB64 (ObjOwn1 of the thing that is held: 0 when nobody holds it, then CurKong = $FFFE and CurObject = 0), $BFE667 (ObjStage of the thing, where it has kept the Kong's slot), $BFCCB6
(OtherObject; never seen running). Only $BFBB64 was found to give something else than 0 or 2; it goes on to $BFBBB3 and $BFBBE9 (animations $52 and 7, $68 further: $0BA and $06F, which begin with a picture, so no step runs
with that CurKong) with DB = $BF, where `sta $16AD,y` with Y = $FFFE comes to $C016AB, ROM, and writes nothing: `c/player_buttons.c` takes care of that. Nobody puts CurKong back there, so it stays $FFFE until the next writer;
every caller outside a Kong's routine sets it itself first ($B6F4AE, $BFCA9C, $BFE8A6, $B8838C, $808556-$8085FE), and the steps in $BE run in a Kong's animation, from its state, behind $BF84A7/$BF84AB.
Probably complete; not proved for the steps, since nothing forbids starting a Kong's animation for another object.

## Bugs and oddities of the original
- $BDF3A1 frees only the first of several lots. An object of kind 13 or $B58041 that is removed the normal way keeps the others taken until the level ends; $81D894 is the one routine that frees all.
- With the camera less than 32 pixels from the start of the level an object at x = -32 to -1 counts as outside.
- $BDF2EF counts below 0. A palette place with negative users is free all the same.
- $BDF3F5, $BDF408, $BDF419: when only the tiles are missing the answer is "none", but $86 names the slot.
- Command $86 of the scripts in $B5 skips two bytes more than $84, $85 and $87. No script uses it.
- A word of an animation script read at the bank's last byte ($BEFFFF) takes its high byte from $BF0000, which is the RAM's address 0: `lda a:$0000,y` goes on into the next bank. No script lies there; a "go to" read from the middle of a step can lead there (the bytes at $BECA4B name $FFFE). The C reads the same (2026-12-25).
- The commands of the scripts in $B5 take the object from NewObject anew and write its fields with DB = $B5. After a field write that has changed NewObject (see below) that is no slot, and the writes go to ROM or other memory. The C assumes a slot there; a real call that broke this would be reported by the check.
- The scripts in $B5 write a field as `tcd; sta $00,x` with X = the object, read from NewObject at the entry and after each command, not for each field. A field whose address plus the object is $86 changes NewObject itself, and the fields behind it still go to the old object. No script of the game does that; one entered a byte off does (found by enemies2, 2026-12-24).
- $BDF6CB computes the address of the entry and does not use it; for an object that is not from the list it writes to ROM.
- $BFA6EC subtracts without setting the carry: how far below the picture a Kong may fall depends by one pixel on what the last step of its animation compared.
- $80C3ED adds without clearing it: the carry comes from $BFC392 through $BF8000, and the camera's goal is one pixel further.
- $BDF4CF: for an object of a group X is afterwards the number of the entry, not the object. Nothing seen that uses it.
- $BEDE3D: when there is no room for the missile, the word that is cleared belongs to the slot where the search ended.
- $BEE808 is to give the enemy a new speed, and takes its attributes for the speed.
- $BED1D9 works out how high the spring throws, and then does not use it: always $0600.
- $BEEE6D goes on when no part could be made, and writes into the arrays of slot 0.

## Finish, 2026-12-25
- New C for what nothing reaches (compared by aimed invented calls, build/scratch/fin_player/hooks/objects1.c): `unused_command_kong_animation` ($B581A3, command $8D of the scripts of things: a Kong's
  animation for the new object; none of the 1437 scripts has it), `unused_kind_0` ($BDF8F4: $BDFE8D leaves at kind 0 before the table is asked), `unused_kind_12` ($BDF8F6: kind 12 stands in groups
  only, which $BDFC7B makes itself). Kind 14 ($BDF8F7) stands in no list; its line no longer asks for the entry's kind, and all 58 instructions ran by invented calls. $BDFC3C-$BDFC79 (a group's
  member of kind 12 becomes a thing of type $5B that does nothing) ran by aimed calls, $BDFC41 (no slot) too.
- `unused_event_bit_0_on` ($BDFD5E) and `unused_event_bit_2_on` ($BDFDC3): 10 bytes each among the events of kind 8, named by none of the lists' entries and by no code. C is written; the listing has
  them as data until `make disasm` takes cfg/entries.d/objects.txt, so they are not compared yet.
- Cannot run: $BE993A (`rtl` behind the lost life), $BED262 in `throw_up`.
- **Types in no list**: no script of bank $B5 sets $03, $04, $11, $21, $2D, $33, $3A, $49, $59, $5F, $60. Stores with a number given in place: $03 at $BDF983, $BDFAED, $BDFCE1 (in the code of the lists'
  kinds, so $03 is made there; which kinds: not followed); the others only for the screens' actors in $80 and $BC (the same memory, other tables). Computed stores: command $94 of scripts, $B6D55F (table: $16,
  $34, $15), $B8841A and $BF849F (give back). The 18 make-calls with a script from elsewhere all end at a word given in place or at a table ($B6BCD8, $B6CDA5, $B6CCEA, $BFE265) or at a field a
  script filled (OWN1-3: $B6C941, $B6CA00, $B6CA2E, $B6D004, $B6E65E); the tables' words were not all followed to their types: later. $13: its script $B5E27D is named by no list, no code and no
  table (the ROM was searched for the word in the code banks): nothing makes it. $07: scripts $B585D1 ($BEA9E1) and $B585ED ($BEAEA1), animations $CB and $CC; build/play/INDEX.txt has type $07 in the
  recording `game`. $4E (lightning, script $B58DA7, $819079): needs bit 2 of the wanted weather on while it is off in the shown one, outside the snow; only $BDFDC3 would set it alone, and nothing
  reaches that: nothing makes $4E.
- Still only forced: the weather events $BDFD9D, $BDFDA2 (x 2281 / 2840 in rooms 36, 40: no recording gets there), the 31 step routines of the list above, and `script16` at place $FFFF (aimed only:
  no script lies there). Later.
- $BDF69F-$BDF6CA: undecoded code that only the makers' routines $BCAE0A-$BCAE6D call (found by fin_loader; entries BDF69F, BDF6AA): no C yet. Later.
