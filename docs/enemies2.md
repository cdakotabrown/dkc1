# Doors, bonus rooms, bosses: upper half of bank $B6 ($B6C000-$B6FFFF)
C: c/enemies2_ways.c (doors and exits), _walk.c (what moves about), _help.c (called by others), _bonus.c (type $6C), _prize.c ($6D $6E), _boss.c, _fly.c, _king.c ($70), _rooms.c ($72 $74 $76); c/enemies2.h has what others call.
Names: cfg/labels.d/enemies2.txt, cfg/ram.d/enemies2.txt. Fields of an object: docs/objects.md; OWN1-8 are its free words. $ is hexadecimal, y grows upwards, speeds are 1/256 pixel for each frame, times are frames.
"Seen" = looked at in pictures of the PC program. Everything else is read from the code.

## The types
| type | routine | what it is | where | seen |
|---|---|---|---|---|
| $0D | $B6F5B6 | carries the light: stays 48 pixels above the Kong and 12 before him | made by script $8817 in the levels 54, 61, 132 | no |
| $14 | $B6C4FF | door to a bonus room, open or behind a wall | in the levels' lists | yes |
| $25, $28 | $B6C2C9, $B6C304 | drum with OIL on it, and the fire in it | 64 68 143-145 19 20 194 196 | yes |
| $2A, $2E | $B6C242 | pieces that fall | made by others | yes |
| $43 | $B6C15D | blue butterfly or bird that glides to a place, sits, flies away; hurts nobody | 23 25 118 119 and others | yes |
| $4A | $B6F6DC | the barrel half way | in the levels' lists | no |
| $65 | $B6C0D6 | stars where a barrel has burst: OWN1 of them, one in OWN3 frames | made by $4A | no |
| $68 | $B6C263 | crocodile with red eyes in the mine with the lamps | 49 60 130 131 205 | yes |
| $6A, $6B | $B6C455, $B6C3F1 | end of a level or room: on land, under water | everywhere; $6B in 33 34 42 62 63 191 192 222 223 | invisible |
| $6C | $B6C718 | the master of a bonus room or boss | see below | invisible |
| $6D, $6E | $B6D2CA, $B6D4D8 | barrel that shows prizes; prize or card | made by $6C | yes |
| $6F | $B6F375 | here the Kong comes back from a bonus room | in the levels' lists | invisible |
| $70 | $B6D957 | the bosses, and one enemy of the row game | made by $6C | yes |
| $71 | $B6F4BE | big stone wheel with a face, rolls when the Kong has come to a place | 53 66 88 174-176, 67 89 177 178 | yes |
| $72 | $B6F875 | the clock of an animal's room | 108 166 210 211 | yes |
| $74 | $B6FBEC | what a beaten boss leaves | made by $6C | no |
| $76 | $B6FA6A | doubles the bananas | 108 166 210 211 | no |

## Hurting and being hurt
| type | what defeats it | what it does to a Kong |
|---|---|---|
| $28 | message $20 (something thrown) to the drum $25: it falls, the fire is out | the fire hurts a Kong who has just come down on it; the drum carries him |
| $68 | nothing in this code | hurts who does not come from above, while it walks; not when it stands |
| $71 | nothing | hurts, with box $11 |
| $70 thrower | what $BFC722 takes as a defeat | hurts, but not who comes out of a barrel |
| beaver | message 1 from a Kong whose y is $013F or more | hurts; a message with bit 2 (he rolls, probably): sends him back with speed $0400 |
| drum | nothing: it breaks after six rounds | hurts while it falls |
| bee | what $BFC722 takes, five times (OBJ_ANIM_PLACE of the master, from script $F9B7); not while it is pale or hunts | hurts |
| bird | any message once its nuts are thrown (PROOF 0); before that it sends the Kong back | hurts; so do the nuts |
| king | from above, while his crown is off (stage 4) | hurts; so do crown and balls |

## Doors ($14) and ways back ($6F)
$14: 0 closed, a wall with its own picture; 5, 6 the same, the wall belongs to the scenery; a message breaks it (five pieces, shaking $0500) and it stays open (`mark_collected`). 4, 7, 8 open: the Kong goes in when he does not walk away from it and stands
on the ground or is shot. 2 he walks in, 3 the picture gets dark, then $B884B6 loads level OWN1; `ReturnLevel` ($0565) = OWN2. OWN3 bit 0: the door is on the left. $6F in the level: 0-2 or 3-6 wait until LevelNumber (still the room) is OWN1, $30 frames
later the wall breaks from behind and the Kong is shot out; with 3-6 the hole stays.
$6A, $6B: the Kong is beyond its x: state ST_EXIT_SLOW and `KongGoesTo` = OWN1, or ReturnLevel if that is 0; then the level is marked as done. $4A: from now on the level begins at room OWN1; if it has begun here, the Kongs are inside of it for $3C frames.

## The master, type $6C
States 2-12 set up the room in the first frame, state 0 runs the game by OBJ_STAGE (table $B6CAA7, 9 entries), state 1 waits until the prize OWN1 is gone and sets `LevelEnd` (1 won, 2 not). OWN1 ... OWN5 are the members, or the scripts of what a boss sends out.
| state | stage | the game | levels |
|---|---|---|---|
| 2 | 0 | one barrel, whatever it shows | no level's list |
| 3 | 0 | three barrels, three alike | 26 50 97 107 151 157 160 193 215 |
| 4 | 0 | four barrels, K O N G in their places | 78 154 180 202 |
| 5 | 1 | the prize jumps among four barrels and hides in one: TURN_TIME gets shorter with each turn | 27 80 87 103 152 159 163 220 |
| 6 | 2 | a row of enemies; the prize when all are beaten | 5 83 158 184 195 |
| 7 | 3 | cards that circle, to be taken in their order; some give orders to all: faster, other way round, to the middle | 32 86 183 190 197 |
| 8 | 4 | the beaver | 224 226 |
| 9 | 5 | the drum | 227 |
| 10 | 6 | the bee, with two helpers (type $24) that come back OBJ_GROUND_GAP frames after they are gone | 229 |
| 11 | 7 | the bird | 225 228 |
| 12 | 8 | the last boss and his false credits | 104 |
Who comes alone into a game finds a barrel with the other Kong ($B6CA79).
Barrel $6D: 0 begins, 1 shows its list of prizes, 2 hit, 3 4 / 7 8 the prize blinks, 5 goes to the place of barrel 1 in 16 frames, 6 there (the master counts them in each frame), 9 begins later, 10 11 the game with the hidden prize.
Prize $6E: 0 in a barrel, 1-3 falls and bounces, 4 a banana, 11 in an arc, 12 13 to the Kong; taken or at rest it becomes another type by the table $B6F17B. Card: 5 circles, 6 7 a wrong one was taken, 8 9 all taken: one after the other, 10 to the middle and out again.

## Type $70
| state | |
|---|---|
| 0-3 | blue crocodile on four legs of the row game: walks between two borders ($B6DA88 turns it), throws prize $0F ($B6DAC2), each time faster ($B6DAFD); 3 was hit, blinks for $78 frames; 2 falls |
| 4 | a beaten boss: only its animation; the master looks for this number |
| 5, 6 | beaver: on the ground, jumps |
| 7 | drum, stages: 0 1 begins a round, 2 over the Kong, 3 waits, 4 falls, 5 lets enemies out and waits until none of that type is left, 6 7 after the sixth round falls and breaks. Each round: OWN4 frames less to wait, OWN7 jumps more |
| 8 | bee, stages: 0 new goal, 1 2 in waves from side to side, 3 hit, 4 5 pale, gets angry, 6 hunts the Kong for OWN5 frames, then the next round, harder |
| 9 | bird's head, stages: 0 1 appears at one of four places, 2 comes, 3 throws OWN1 nuts, then can be hit, 4 5 goes, 6 away, 7 hit, 8 sends the Kong back, 9 beaten |
| $A | nut: breaks at the ground, falls out |
| $B | king, 21 stages, below |
| $C | his crown: thrown, comes back |
| $D | blinks |
| $E | cannonball: at the ceiling, falls, bounces once |
A bee or bird begins each round with values from the master's script; after a hit each has a neighbour added to it (speed, nuts, frames, speed of the animation).
**The king** goes on by a list ($B6EB7A). Stages: 0 1 waits for the camera, 2 reads the list, 3-5 crown off, can be hit, 6-8 runs to the other side, 9 10 jumps, 11-13 balls, 14 15 an animation, 16 sends a number to the master (1: false credits, 5: beaten),
17 waits, 18 the false end: the Kong walks to the middle and cheers, 19 stops the camera, 20 a pause. The false credits happen once: GameFlags bit 14.

### Who writes the state of a type $70
$B6D95E jumps through the table $B6D961-$B6D97E (15 words) by the state, without a check; behind the table stands code. A state from 15 on leads anywhere: an invented $FFCD went to a `plb` at $B6BD9D whose `phk`
had not run, and the data bank became a byte of a return address (build/handoff/faults.md, B1). So there is nothing the C could repeat, and the C assumes a state below 15 (c/enemies2_boss.c, `type_70`).
The states a type $70 can get, from every write to ObjState in the listing (build/scratch/fin_things/statevals.py: 418 writes; 408 are a constant, `inc`, `dec`, `stz` or `sty`):
its 13 scripts give 0, 5, 7-$E; its own code writes 1, 3, 4 and steps down once (6 to 5); its master writes 4 ($B6D1FB); the steps of its animations give 2, 4, 6. The 10 computed writes are not for it:
$81D516, $BF9CB5, $BFE8F0, $BE80DD (puts back what the state was), $B6F7BE and $B6F7D7 (the Kongs' kept states), $B6D2F8, $B6D308, $B6D559 and $B6D7FD (types $6D, $6E). Not followed: writes through pointers that the listing does not name.
The assumption has to stand twice. The type's own one holds when its C is called. Where the frame's logic ($8099E9, levelrun) is compared as a whole, the original's side runs without any C, and an invented
state from 15 on broke it there; `assume_objects` of c/levelrun_frame.c says the same for every slot (written by that area on 2026-12-25). With it the one-off failure is gone:
`build/scratch/faults/one.py <program> levelrun 17 playlevel227 NATIVE_SWEEP=-` gives 2 fails of `logic_boss` ("brk executed at $B600B9") without the line and none with it (a copy, build/fin_things/v/b1_state70).

### X after an animation
$B6D99B, $B6DA4F, $B6E06F, $B6E132, $B6E901 and $B6F065 go on with X as $BE80E1 leaves it and do not load it again; `blink_ends` and `fade_colours` take their object from X. In the game that is the object.
The C follows X (`after_animation`), as `type_69` of the first half does: with invented values the animation leaves another slot there, and the bee's hunt and the thrower differed (2026-12-25, 493 and 623 differences, 0 after).

## The animals' rooms
$72 counts seconds; a "second" is the low byte of OWN4 + 1 frames, different in each room ($10-$25). At 0 the bananas become lives, two bananas a frame, a hundred for a life; 999 count as 1000. $76, when touched, stops the clock (bit 7 of $0685), blinks, and the
bananas that were there at that moment are counted twice, at most 999.
$74 waits until the Kong cheers (animation $63), marks the level, falls down beside him on the side with more room and bounces four times.

## Tables in this half
All of them are read by the C from the ROM.
| address | layout | end |
|---|---|---|
| $B69367 | gaps of ropes (used by $B6FCCA): 4 records of 4 words: two pairs of heights | $B69387 is code |
| $B6CCEA | 6 words: addresses of the arrays OWN1-OWN6 | $B6CCF6 is code |
| $B6CDAF | 3 scripts: prizes 5-7 | $B6CDB5 is code |
| $B6DE0B | 20 records of 3 bytes for the drum, read from the last to the first: speed up, frames; bit 7: the enemy goes to the other side. 0 frames: an enemy comes out | $B6DE47 is code |
| $B6E3B7 | 4 records of 4 words: where the bird stops (x, y), how much further out it appears, OBJ_ATTR | $B6E3D7 is code |
| $B6EB7A | the last fight. First $0284 bytes: entries of pairs (field of the master, value), 0, place of the next entry. Then numbers for jumps (5 words: direction, speed up, gravity, height, animation) and balls (count, speed, frames, gravity, frames between two, pause, then the places) | $B6EF5A is code |
| $B6F0FD | 21 records of 3 words for the prize kinds 0-20: picture, palette (0: any), height | $B6F17B, where the next table begins |
| $B6F17B | 20 records of 4 words for the kinds 1-20: type, animation, state at rest, state when touched ($FFFF: cannot be) | $B6F21B, the pointers |
| $B6F21B | 6 pointers to lists of a barrel: frames, kind; $FFFF: from the start | the first list $B6F227 |
| $B6F2AB | 12 pointers to layouts of cards: how many (byte), then number << 8 with kind; numbers from $80: order | the first layout |
| $B6FCA8 | 5 words: speeds of the bounces, 0 at the end; $B6FCB2: 4 words shaking | $B6FCBA is code |
Kinds: 1-4 the letters K O N G, 5-7 balloons, probably, 8 one banana, 9 15 17 bunches, probably, 10-13 the animals' tokens, 18-20 the orders, $80 and more signs on cards.

## Memory
$0565 where a room leads back to; $0685 who doubles; $1E0F (`PictureZone`) here how far the false credits are: 0 no, 1-4, 5 beaten; $7F36B5 (`NameShown`, c/ground.h) the false credits run; $1E2D the two digits of the clock; the numbers of the bananas: docs/ground.md.

## Quirks of the original, kept
- $43: `clc` stands before `lda #$0210`: the second goal is a fixed height, not one relative to the first.
- $6A is not put back while it is below the picture. $4A writes to slot 0 when no animal is there.
- Thrower: in its first frame it is moved by the number of the master's game (2), since Y still names the master ($B6D990).
- Beaver, hurting the Kong when no slot is free for the stars: it stops another slot instead of itself, because X is where the search ended ($B6DC0B).
- Drum, stage 5 (it is open and lets enemies out, $B6DD33): the only stage that does not load X with the object. X is still the index into the table of the stages, $0A, so the picture, the times and the
  rounds are those of slot $0A, whoever the drum is. The game holds together because the drum is in slot $0A (seen in the recording `beatdrum227`; why it gets that slot was not followed up). Found by an
  invented call with another slot, 2026-12-24; `build/enemies2/xaudit.py` looked at the 191 entries of all tables of this half: no other one uses X before loading it.
- The winner of a game with barrels is removed without the question whether there is one (`lda #1` before `jsr $B6CD81`, which looks at the zero flag); the other members are asked for.
- Bee: the pause between two sounds has the carry of the random numbers added ($B6E179).
- Nut: the limit of its fall, -$0800, is only looked at in the frame the speed becomes negative; it never works ($B6E71C).
- Crown: bit 1 of the turning point is added to its speed ($B6F034).
- $B6F047 keeps a sign in $4C, and $B6E194 uses the same word at the border of the room.
- Small stars of a card: `sbc #$FFFC` adds 4 where 4 less was meant, probably ($B6D90E). Row of enemies: a half that would be negative is computed by code that never runs ($B6CE56).
- $B6FD02 asks for a direction and does the same for both. The king writes his number to $0100, which nobody reads, probably.

## Never reached
Code that nothing found calls or jumps to (searched: every `jsr`, `jmp`, `jsl`, `jml`, branch and table entry of the listing, and the ROM for the bytes of such instructions; docs/dispatch.md lists the tail, too).
Decoded since 2026-12-24 through cfg/entries.d/enemies2.txt, left from the makers; in C since 2026-12-25, compared in invented calls only (no real call can exist):
- $B6C5B8-$B6C5C8, `unused_set_way_back` and `unused_note_way_back`: two ends of a door's way. $B6C5C1: `ReturnLevel` into $40 (`LevelOnMap`) unless it is 0, ends with `rtl`; if it is 0, on to $B6C5B8: $40, then OWN2 into `ReturnLevel`, ends with `rts`. The two
  returns do not fit each other: called either way it would crash in one of the cases, so the C of $B6C5C1 assumes ReturnLevel is not 0. The live code beside it ($B6C5A3) does the second half.
- $B6DA07-$B6DA24, `unused_fall_out`: puts the current object into state 1, clears $11A1, speed up $0600, a height $F4 in $0B8D, animation $010A. A beginning of the thrower that was replaced, probably.
How it is known that nothing reaches them: no `jsr`, `jmp`, `jsl`, `jml`, branch or table entry of the listing names $C5B8, $C5C1 or $DA07; the tables beside them end before ($B6D961-$B6D97E has 15 words, none is $DA07).
Not code of this ROM:
- $B6FDB0-$B6FF4B is what an earlier, longer build left behind the end of the bank's code: the same 412 bytes as $B6FC14-$B6FDAF, 339 of them equal, the others are addresses: its own, $019C higher, and the fields
  of the objects, $12 higher ($103B for $1029), and the routines of other banks at other places. It begins in the middle of an instruction. $B6FF4C-$B6FFFF are zeros. It stays `.incbin`.
  Looked at again on 2026-12-25: 339 of 412 bytes equal, 57 stretches differ, 41 of them by $12 and 10 by $019C; $B6FF4C-$B6FFFF are 180 zeros; $B6FDB0 is the fourth byte of the copy of `lda $1017,y / cmp #$0063` ($B6FC13),
  so the copy lacks its beginning. No decoded instruction of the listing has a target from $B6FDB0 on (the 13 places of the ROM whose bytes look like a `jsr`, `jmp`, `jsl` or `jml` to there are no beginnings of instructions).
State 2 of $6C (one barrel): no script uses it. $0D was compared with invented calls only: it never appeared in our runs.

## Finished, 2026-12-25
Every instruction of $B6C000-$B6FDAF belongs to a routine with a NATIVE line (`tools/left.py`: in no C 0, comment 0, range 0; before: 32 in no C). New lines on entries of tables, so that what stood behind them is compared by itself:
`row_gives_prize` $B6CE43 and `next_master_comes` $B6CFF1 (stages of the master), `bee_begins_round` $B6DEA8, `bee_hunts` $B6E08C, `nut_flies` $B6E711, and the three unused ones above.
Never compared, 5 instructions, read against the listing: $B6CE5D and $B6E721 cannot run (above, "Quirks"); $B6E124-$B6E12A, the hunting bee hurts the Kong in a frame in which its own picture is hidden: it gets the picture back
(`OBJ_PICTURE = BLINK_PICTURE`), then the animation alone, without the fading: not met in play or in invented calls (it needs a hurt Kong and a picture of 0 at once). $B6DED6-$B6DED9 and $B6CFFB-$B6D00A ran in comparisons now.
Runs (short ones only): the 12 routines in rooms 195, 190 and the recordings playlevel229, playlevel225 with invented values: 0 FAIL; the bee alone, recordings playlevel229 and beatthrow229, 400 invented calls for each real one: 0 differences in 259322;
`type_70` in the recordings beatlast, beatdrum227, beat224, playlevel104: 63265 real calls, none breaks the assumption. `tools/results.py enemies2`: 0 of 130. `tools/test.py --only c-enemies2`: PASS.
Planted faults, each in a copy: 9 found (way back twice, the row's height, the next master's picture, the unused fall, the bee's goal `>` for `>=`, the hunt's $5A, the nut's speed, `o` for X after the animation);
not found: the next master without `OBJ_PICTURE = 0` (the new object has none anyway) and with `> 1` for "its prize is gone" (no invented call had a type 1 there).
The long series of the area was not repeated on these files (owed).

## Checked, 2026-12-24 22:20, with the comparing runtime published at 21:28
Series: `build/enemies2/all.sh`, `cov3.sh` (the predecessor's rooms, seed 1-2) and `mine.sh` (seeds 3-5, 33 other rooms, 22 recordings of goals, whole levels and rooms), `--sweep` for doors, exits, prizes.
Of 122 routines 98 PASS, 18 FORCED, 4 WEAK, 2 NODATA (`hit_from_right`, `in_range`: change nothing, compared in invented calls and inside their callers), 0 FAIL (series repeated on 2026-12-25 00:05:
`o31.txt`, `o32.txt`, `r1`-`r4.txt`). One broken run: a card forced into state $C, a prize's state; the original alone breaks in the same way.
Never compared, read against the listing: 14 of 5380 instructions (`build/enemies2/never.py cover_o25.bin cover3_o26.bin mine.bin aim.bin covc.bin`): $B6CE5D and $B6E721 cannot run; $B6CFFB-$B6D00A (the cards' master
goes when its prize is taken), $B6DED6 (the bee's goal below its master: needs a height that wraps), $B6E124 (the bee gets its picture back). Lines of C that the predecessor's series alone never ran: 15 of 2404 (`tools/ccov.py show build/enemies2 enemies2 -l`).
Planted faults, each in a copy: 9 of 9 files found (`build/enemies2/myfaults.sh`; walk with `type_43`), and the limits $B6D39A and $B6DBD7 moved by one.
Faults of the C repaired on that day: `LEVEL_FLAGS` read ROM where the CPU reads bank $82 (numbers from $177F on); the winner's removal; Y after a member could not be made; the drum's stage 5 (above). `type_71` asked for its state after the animation, which may change it: the way it ends ($B6F4D2 or $B6F4E5) is decided by the state at entry (found by `objects`).
