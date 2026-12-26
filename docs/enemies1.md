# Enemies and things of the levels, lower half of bank $B6 ($B68000-$B6BFFF)
C: c/enemies1_walk.c, _fly.c, _make.c, _shown.c, _thing.c, _cart.c, _colour.c; c/enemies1.h has what others call. Names: cfg/labels.d/enemies1.txt, cfg/ram.d/enemies1.txt. Fields of an object: docs/objects.md.
An object comes here by its type through the row of `jml` at $BF8360. $ is hexadecimal, y grows upwards, speeds are 1/256 pixel for each frame, times are frames.
"Seen" = looked at in pictures of the PC program, in a level that begins next to the object. Everything else is read from the code. OWN1-8 are the free words of an object ($1375, $13E9 ... in c/objects.h).

## The types
| type | routine | what it is | levels whose lists name it: how many, the first ones (docs/levels.md) | seen |
|---|---|---|---|---|
| $0E | $B6BAB1 | brown vulture that sits and throws nuts | 28: 8 14 22 37 47 53 54 57 61 ... | yes |
| $34 | $B6A702 | balloon: 1 to 3 lives | 33: 2 6 8 14 22 36 37 40 46 ... | yes, the red one |
| $36, $3E | $B69990, $B69A0A | makes snowflakes; one of them | made by the weather | no |
| $3F | $B6A93B | a piece that flies away | 1: 92 | no |
| $45 | $B6836E | golden animal token | 100: 0 1 7 8 9 10 11 12 14 ... | yes, the ostrich |
| $46 | $B685C0 | strong crocodile, blue or purple in a dark cave | 26: 18 19 20 36 40 41 47 53 57 ... | yes, dark |
| $78 | $B685C0 | the same routine: grey muscular crocodile | 4: 43 44 134 135 | yes |
| $48 | $B6879F | nothing to be seen; makes the platforms $3D that cross the picture (docs/things.md), by a list | 5: 24 35 125 126 127 | itself invisible |
| $49 | $B69387 | nothing found makes one | | no |
| $4B | $B693EE | dark vulture that flies up and down and throws | 21: 24 35 47 57 101 125 126 127 136 ... | yes |
| $4C | $B696EC | steel drum with a skull; enemies come out of it | 12: 10 24 35 45 81 125 126 127 128 ... | yes, with snakes |
| $4D | $B68738 | green frog-like hopper | 55: 8 10 14 18 22 36 37 39 40 ... | yes |
| $4E | $B6990B | lightning | made by the weather | no |
| $4F | $B686CD | vulture that flies along | 52: 36 39 40 43 44 47 48 57 58 ... | yes |
| $50 | $B69B44 | orang-utan that throws barrels | 30: 13 29 47 54 57 61 64 65 68 ... | yes |
| $51 | $B69C0E | mine cart | 8: 39 46 56 59 140 141 142 204 | yes |
| $52 | $B6A653 | its sparks | | no |
| $53 $54 $55 | $B6A94D | green shark, blue striped shark, piranha | 9: 33 34 42 62 63 191 192 222 223 | yes |
| $56 | $B6A9BD | squid | 5: 33 34 42 62 63 | yes |
| $57 | $B6AA30 | octopus that waits, then follows a way | 6: 62 63 191 192 222 223 | yes |
| $58 | $B6AC21 | platform on a way, with or without fuel | 10: 47 48 57 58 136 137 138 139 161 ... | yes |
| $59 $62 | $B6B0A1 | shot that flies straight on; $62 is the clam's pearl | made by others | $62 |
| $5A | $B6BA50 | swinging lamp, the middle of the light | 20: 43 44 48 49 54 55 58 60 61 ... | yes |
| $5C | $B6B06E | drum of fuel | 3: 48 58 139 | yes |
| $5D | $B6BBF9 | nothing to be seen: a rectangle that changes the camera | 10: 33 34 42 62 63 166 191 192 222 ... | invisible |
| $5E | $B6BC78 | what a barrel or the like throws out, until it lands | made by others | no |
| $5F $60 | $B6BD1B $B6BD3D | nothing found makes them; $60 is one `rtl` | | no |
| $61 | $B6BD56 | clam that spits pearls | 4: 191 192 222 223 | yes |
| $63 | $B6BFF2 | barrel STOP / GO, or a switch for the lamp | 11: 49 54 55 60 61 73 130 131 132 ... | yes, STOP and GO |
| $64 | $B6BE58 | nothing to be seen: the light of the room | 17: 49 54 55 60 61 65 69 73 100 ... | invisible |
| $69 | $B6A892 | the counter of lives | everywhere | yes |

## Hurting and being hurt
| type | what defeats it | what it does to a Kong |
|---|---|---|
| $46 $78 | something thrown ($20); the first Kong, but not with animation $67 (the slap); the animals of type 9 and $B, probably. Anything else makes it stop and laugh | hurts |
| $4D $4F | any message | hurts |
| $0E $4B $50 $53-$56 | what $BFC722 takes as a defeat (docs/things.md) | hurts; under water without asking who was stronger ($BFC747) |
| $57 $59 $61 $62 | nothing in this code | hurts |
| $4C | message $20 | solid: carries the Kong and stops him ($B696D8) |
A defeated one is thrown up ($0600), moved in front of everything (layer $F4), can no longer be touched and is taken out below the picture (movement $64; type $50: $6B).

## States
- **$46 $78** ($B685D0): 0 walks (movement OBJ_STAGE); 1 falls; 2 stands and laughs; the animation $151 gives back the speed from OWN4 and the state.
- **$4F $4D**: 0 moves, 1 falls. **$53-$55** the same. **$56**: 0 by its speeds, 1 sinks, 2 falls.
- **$0E**: 0 waits OWN1 frames, 1 throws (animation $0FC calls $B6BB2A), 2 falls.
- **$4B**: 0 begins, 1 goes to a height, 2 swings about its place, 3 throws (animation $0FF calls $B695D1), 4 has thrown, 5 falls.
- **$50**: 0 waits OWN5 frames, 2 throws (animation $167 calls $B69BE7), 1 falls. OWN1 is the barrel it holds.
- **$57**: 0 waits until the Kong has passed one or two lines ($B6AA97), 1 flies its way, 2 stays there.
- **$58**: 0 waits for the Kong to come near, 1 until he stands on it, 2 goes, 3 shakes without fuel, 4 sinks. Each frame costs OWN6 of Fuel; its five lights stand for $2000 each.
- **$45**: 0 lies, 1 flies to the row, 2 leaves, 3-5 the third one: everything stands still, the three blink, the Kong goes to the animal's room.
- **$34**: 0 stands OWN1 frames, 1 rises, 2 flies to the counter, 3 and more: gives the lives. **$69**: 0 comes, 1 counts, 2 goes.
- **$4C**: 0 waits, 1 flash, then the enemy 16 frames later, 2 broken. Nothing comes when the Kong is within 48 pixels or three made objects are in slots $06-$1C.
- **$5E**: 0 flies up, 1 comes down, 2 becomes the object of script $B6BCD8 + 2*OWN1.
- **$61**: 0 begins, 1 waits, 3 an animation; the commands are below.
- **$63**: 0 can be touched, 1 rests 33 frames and until nobody touches it, 2 lamp on. **$64**: 0-2 by the switches (begin, on, off), 3-5 by itself (begin, on for OWN3, off for OWN4).

### The mine cart, type $51 ($B69C1D, 18 states)
| state | |
|---|---|
| 0, 1 | stands and waits for a Kong who falls into it |
| 2 | runs on empty; he may fall in again |
| 3 | with the Kong. B: OBJ_STAGE = 0: he jumps out of it; 1: the cart jumps |
| 4 | from a list: a cart that jumps; gone when the Kong sits in one already |
| 5 | the cart jumps; without B held it falls sooner |
| 6, 7 | stands with somebody else (type 5) in it |
| 8, 9 | a wreck |
| $A, $B | comes along with somebody else in it |
| $C, $D, $E | end of the level: rolls away, picture gets dark, on to the map |
| $F | has hit a cart or wreck; $10 the Kong fell into it once more; $11 rolls on without him |
The speed is OBJ_WANTED_X (what the slopes have added, at most $0200) + OBJ_PUSH_X (by the tilt). The tilt (0-16, 8 is level) comes from the kind of ground; it chooses picture, places of the Kongs and of the sparks. While a cart with a
stranger comes, $1E10 is $FF: that makes the word $1E0F negative, so the sounds of the Kong's own cart are left out.

## Lists and tables in this half
All of them are read by the C from the ROM.
| address | layout | end |
|---|---|---|
| $B68813 | 9 lists for type $48, records of 10 bytes: routine (always $B687ED), speed upwards, frames until the next, x as seen from the maker, y in the level | a word 0, then the address to go on at; behind the ninth stands no $87ED |
| $B68A4E | 17 lists for type $4C, records of 6 bytes: routine ($B69871 type $29, $B69881 type $4D, $B69891 type $1A, $B698A1 type $2F), frames, wanted speed x | the same; ends at $B68B16, where the next word is no routine |
| lists of $0E, $B68EE2-$B68F93 | 3 words: frames until the next, speed x, speed y | a negative word, then where to go on |
| lists of $50, $B689AE-$B68A4D | 2 words: speed of the next throw, frames | the same |
| commands of $4B, $B688EB-$B689AD | 0 n wait; 1 n go to n above the start; 2 throw; 3 word go on at; 4 word speed | 5 routines at $B6954E |
| commands of $61, $B691CE-$B6929A | 0, 3, 6 animations $17F $181 $180; 1 n wait; 2 word word shoot; 4 word go on at; 5 word speed of the animations. The lists use neither 0 nor 5 | 7 routines at $B6BDAF |
| ways of $57, $58 ($B6AAC9) | x, y; $FFFD address; $FFFE speed (bit 15: the points are distances) | $FFFF |
| $B680B5 | 16 rows of 16 words: how far a rope hangs to the side, for pictures $2670-$26AC, every 16 pixels down | $B682B5 is code |
| $B6BBC5, $B6BBF1 | openings in the mines: lowest y, x from, x to | a word that has no bit in common with x (see below) |
| $B6BCD8 | 22 scripts for type $5E | $B6BD04 is code |
| $B6BFE2, $B6BFE5 | frames between two changes of the light | 0 |
| $B6A086, $B6A0A8 | 2 * 17 bytes: place of the second Kong in the cart, x and y | tilt 0-16 for either Kong |
| $B6A2FA | 7 * 2 bytes: tilt by the kind of ground and its direction | $B6A308 is code |
| $B6A38A | 17 bytes: picture by tilt, bit 7 mirrored | $B6A39B is code |
| $B6A4EB, $B6A50D | 17 words each: how a tilt changes the speed; the most it pushes | $B6A52F is code |
| $B6A60F, $B6A631 | 2 * 17 bytes: places of the wheels | $B6A653 is code |

## What both halves of the bank share
$B6C06F (picture of the lamp switch) and $B6C128 (from a place in the level to the picture) lie in the upper half, but only this half's types and their like use them; they are in c/enemies1.h. States of type $63 are at $B6C002-$B6C05A.
The upper half calls $B696D8 ($B6C2D8), $B6A85D, $B6A816 and $B6AAC9 ($B6F52E). Others call $B68000 ($BFEE5B, ropes), $B6BB67 (player, $BF859D), $B6A816-$B6A87A (lives), $B6B0AC-$B6B33E (light of a level, $818FD0 on).

## Memory
| address | meaning |
|---|---|
| $0571-$0574 | AnimalTokens: how many of each animal, 0-3 |
| $0575, $0577 | Lives; LivesShown is what the counter shows |
| $1E0F | the cart in use. In the levels under water it is the camera's zone (docs/ground.md) |
| $1E11, $1E12 | bit 0: the Kong is in a passage; the zone it began in (docs/ground.md) |
| $1E1B | Fuel, $4000 at the start, at most $A000 |
| $1E1F | PalettesHeld |
| $1E21 | LampTime |
| $1E25, $1E27 | LifeCounter; the token that flies or stands in its place |
| $DD, $DF | the lamp's place; x = $FE00: no light |
| $1AFF | the bent rope the Kong is at |
| $7F04A0, $7F0D58 | sprite palettes as three words for each colour, and what has to be added 32 times |
| $7F3769 | sound of the rolling cart |

## Slips of the original, all kept
1. $B68613 (type $46): without a sender the word in front of KongAnimal is read as the animal: the buttons that are new. The sender is also cleared before it is used to turn to him.
2. $B6AAC9: the shorter way is made at twice its speed (one shift too many); with a negative shift it is halved only once.
3. $B6BB67: the end of the list is tested with `bit` against x, so at some x the list ends too early.
4. Type $51 in state $B goes on with the rider $FFFF after that one has gone ($BFF1CF, $BFF1E1). It then reads and writes the words one byte below those of slot 0.
5. $B6A66C: the number of the slot, divided by 4, gets into the tiles of the stranger.
6. $B6A599: a spark without a free slot is written to slot 0. $B6A816 does the same with the counter.
7. Type $0E steps its animation twice in each frame while it throws. Type $61 hurts twice in the frame in which its waiting ends.
8. Type $50 never looks whether it is outside the picture.
9. Type $45: for one or two tokens the places of the others are read from the code in front of the table $B68466. They are not drawn.
10. Type $58 sinks for ever in rooms $30, $3A and $8B: at some x that ends the level (LevelEnd = 2).
11. $B698B1: for ways out 1-3 the speed upwards becomes 0 or 1, not $0100, probably a slip.
12. LifeCounter $FFFF ("asked for", $80A380: a hundred bananas while no counter is there) is taken back by $B8B62F later in the same frame, but the frame of the house (levels 92 and 94) does not call that. A balloon (92 has one) then takes it for a counter: lives and "on its way" go to the word one byte before slot 0 ($1374, $14F8), no counter appears, and the balloon looks there for the counter's height. Whether bananas can still be counted in that room when no counter is there was not found out; seen only with the state set by hand.

Not reached by anything found: $B69B78 (7 bytes), $B6AD67 ($36 bytes of code), $B6BD3E ($18 bytes), types $49, $5F, $60.

## How it was checked, and what was not
- Each routine against the original, call by call (`tools/ccheck.py`), partly with a level begun next to the object in question; three things were set up by hand because play reaches them late or not at all: two of each token in store, fuel that goes down faster, objects of type $5E and the balloon that is given at once (script $E55D), both put over the Kong by the game's own maker.
- Only with invented values: $49, $5F, $60 (nothing found makes them), placing the second Kong in the mine cart (two Kongs in it were never met).
- Lines that no comparison has run: the Kong who falls into a crashed cart once more (state $10 of the mine cart); command 5 of the clam, which no list uses.
- **Accepted 2026-12-24.** Lead's check, repeated after objects had given step_animation its limits ($88E2-$EF56): about 45 runs, most with the level begun beside the object. Counted over the whole range $B68000-$B6BFFF, what lies behind jump tables included
  (`ccheck.py --cover`): 5097 of 5276 instructions ran in a comparison, no difference left. The other 179 were read against the listing and agree: $B6AA30 (octopus), $B69D7E-$B69DEC and $B69EAD-$B69EFC (mine cart: the stranger's, the crashed one), $B6A6AF, $B6B07F (fuel), $B6BEF9, $B6BF4D, $B6BF75 (light of the room),
  $B6BACE, $B6A801-$B6A813, $B6A902, $B6BDC4, $B6BE29, $B6B02E, $B6AB89, $B6ADF9, $B6991A, $B6AE63. The earlier number, 3687 of 3909, did not count what lies behind the tables. One difference (next_throw, 1 of 928 invented calls) came from a place between two records: the ROM has 40 records, all ten "go to" lead to the
  beginning of one; the C refuses other places now. Faults planted by the lead in three files: follow_ground found; `wanted > 5` in burn_fuel and `below(who, 6)` in strong_one_takes_message not found, because they show only when three things come together (fuel over $A028, five lamps, no wait; a sender 6 with an animal);
  both compared by hand. 47 of 47 recordings identical; plays: 6 of 7, the seventh (level 57 seed 7, one frame) differs in sprite bytes $F5-$F8 and $FB only, the stack of a screen in a black picture (docs/screens.md, "Stack"), and comes from screens and loader, not from here.
- Boxes of the platform and the drum ($B6967C, $B695EE): also over all distances from -40 to 40 and -45 to 45, 58968 cases each.
- 2026-12-25, three differences of the long test (invented values), all real and repaired by `enemies2`: `burn_fuel` ($B6AFB6) adds the carry of its second `asl` to the picture (a number of lights from $4000 on);
  `type_69` ($B6A892), state 2, goes on with X as $BE80E1 leaves it, not with CurObject; `collect_token` ($B683D2) with a count of 0 (the byte of the kind was $FF) reads its three words from bank $B7,
  since the index $FFFE does not wrap. No ASSUME was added.
- **2026-12-25, finished**: every instruction of $B68000-$B6BFFF belongs to a routine with a NATIVE line (`tools/left.py`: in no C 0, range 0; before 10 and 21). Lines added on entries of tables:
  the mine cart's `cart_stranger_runs_begins` $B69D7E (a second cart is made and runs ahead), `cart_level_gets_dark` $B69E73 (after the crash the picture darkens every 16th frame, then the level is left),
  `cart_caught_again` $B69ECD; `platform_shakes` $B6AD9D and `platform_sinks` $B6ADFD; `balloon_of_three` $B6A80B (given at once); `shooter_command_5` $B6BE29 (the clam's command that no list uses; assumes the
  place lies in the lists $91CE-$929A). Ran in comparisons now: $B6AB89-8F, $B6B02E-39, $B6AE63, $B6ADF9-FC, $B6A80B, $B6BE29-33, $B69E86, $B69ECD on. Read only, 3 instructions: $B69DC1-$B69DC6 (no slot for
  the stranger's cart: the state steps back and it is tried again; the C does the same). `tools/results.py enemies1`: 0 of 134; `tools/test.py --only c-enemies1`: PASS. Planted faults: 7 of 8 found (`platform_shakes`
  only with 3000 invented calls a frame); not found: `& 0x1F` for `& 0x0F` in `cart_level_gets_dark` (1027232 invented calls: the frame counter's bit 4 was never the only one set, probably). The long runs were not repeated (owed).
