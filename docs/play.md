# Play: recordings of buttons that play the game, made by our own program
Tools: `tools/play.py` (search), `tools/playmap.py` (what a level's list puts where), `pc/src/main.c` (`REC=`, `PLAY=1`), the step `play` of `tools/lua/steps.lua`,
`tools/pclockstep.py --scenario play:<name>`. Recordings: `build/play/<name>.rec` (not in git: they are made from the game). The comparison with Mesen2 itself: docs/parity.md.

## A recording
```
DKC1PLAY LEVEL 22 TAIL 300 PADS 1
WANT until :map 600; want 0599/01=01; say level 22 finished
0 0 31
1000 0 3
...
```
One line for a stretch of logic frames: pad 1, pad 2 (hex, the bits of $4218), how many logic frames. Entry n is what is held from the end of logic frame n to the end of
logic frame n + 1; a logic frame ends at the instruction before one of the `wai` of build/logic_done.json. Before the first one nothing is held. The count starts at power-on.
`LEVEL n`: the first level that is loaded is n instead of the one the map chose (the number is changed at $8082AF, as `room:n` and the program's `LEVEL=` do it): this one
write is the only thing besides buttons. `LEVEL -1`: nothing is changed, the game from power-on as it is. `WANT`: steps of tools/lua/steps.lua that say what the recording
claims; they run in Mesen2 after the last pad, and the comparison fails when they do. `$0583 + level`, bit 0 = finished (docs/loader.md).

Why by logic frames and not by video frames: a level's set-up takes many video frames without logic; with readable C in place it takes fewer. The pads between two logic
frames are the same in every video frame, so the same recording plays with the translated code, with the readable C and in Mesen2.

## The search (`tools/play.py`)
The headless program with `PLAY=1` answers on stdout after each command on stdin; it can keep the whole machine in memory (pc/src/savestate.c) and go back to it, at the
checkpoint in the `wai`. The tool reads memory (place, state, lives, marks: docs/player.md, docs/objects.md) and sends buttons. It never writes memory.
- A **cell** is (room `$3E`, x / 32, y / 32, rides an animal). The first machine that reaches a cell is kept; a later one replaces it if it has more Kongs or fewer frames.
  Only places to go on from count: in a level, picture bright, the Kong not in the air or hurt.
- One round: pick a cell, load it, press a few **strokes** (a direction with or without Y for 3-26 frames; B pressed anew and held; Y pressed anew; in water a stroke of B and a
  direction; on ropes up, down, or off with B), and keep going as long as new cells turn up.
- Which cell: mostly one of the 60 nearest to the level's end, sometimes one of the newest, sometimes any; each the less the more often it was tried. The end is the entry of
  type $6A in the level's list (the last entry of the lists of the levels on land; $12 in the mine cart level, $6B under water), read from the ROM by tools/playmap.py.
- Ends badly: a Kong's state $0B, $3B, $4B or $11 with animation $10, a life less, or (unless `--lose`) a Kong less. That round is thrown away.
- A change of screens is waited out without buttons. On the map with the level's mark set: finished; the way is written.
The way in is that of `room:n`: Start again and again until the level's frames run.

## What the search learned on the way (2026-12-24/25)
- **A fall is not a place.** A Kong who walks off an edge stays in state 0; on the ground SpeedY is $FD00, in the fall it goes down to $F800. Places with SpeedY below $FD00
  are not kept (except in water, on ropes, in barrels and in the mine cart). Before that the places nearest to the end of level 18 were all in the fall into a pit.
- **Bosses**: the room is small and the boss can be hurt only now and then, so a cell there is (room, x / 64, y / 64, hits, time / 128) and a round goes on for longer.
  Hits: the boss's hit animation (224-226, 228, 229); for 227, who is not hit himself, his ObjOwn6 ($1503), which counts his rounds 1 to 5.
- **A level that does not get on** for `--stale` seconds (60) takes the time into the cell (64 frames, a round of 512) until it gets nearer: waiting for a platform
  becomes a way of its own.
- **In a barrel that shoots** (state $29) each 8 frames are a cell, and the buttons are "wait" or "B now".
- **Under water** the picture stays inside a zone of the camera (docs/ground.md "Camera zones", c/ground_zones.c) and the Kong inside the picture; the straight line
  to the end leads into dead ends. `tools/playzones.py` reads the zones and their links from the ROM as the C does (table $B8ACAE; nothing of it is kept in a file).
  The search makes a graph of them, counts the zones still to go to the one that shows the end (type $6B), and inside a zone measures how far the picture's corner is
  from the neighbour's rectangle. Picture and Kong: corner x = Kong x - $80, corner y = $7000 - Kong y - $78 (seen: $1A50 + Kong y = $6F88 where no edge holds).
  Half of the strokes aim at the neighbour; a direction held without a stroke sinks along the bottom, which is how walls are passed (222 at x $04A0).
  **Which rectangle opens which link** (type $5D, c/enemies1_thing.c; a link with condition 1 wants $1E11 bit 0, set while the Kong is in a rectangle):
  in 191 the rectangle x $0540-$0640, y $4600-$475C lies in zone 126 and opens its link down to zone 127, the rectangle x $00F0-$0170, y $4938-$4A80 lies in zone 139
  and opens its link right to zone 145. Both lead to side rooms with one way back: **the way to the end of 191 needs no rectangle** (zones 121-126, 128-140, 142-144).
  62 and 222: the same, their rectangles open zones 114 (from 59), 112 (from 84) and 175 (from 174), all beside the way. 34: the way goes through one, zone 30 to 31
  (rectangle x $0110-$0350, y $6D78-$6E30); its other two open zones 1 and 28, beside the way. A rectangle's corners come in either order (222, 34: the second x is smaller).
  Which rectangle belongs to which link is read from their places; seen in the recordings: 139 to 145 and back in 191, 30 to 31 in 34.
  What held the earlier search was not a rectangle: it steered by the straight line and by the list of rectangles.
- **The room number can change in the middle of a level** while the places go on: 48 is in room $8B at x $B327, 49 in room $82 at x $4F8A, where the level's first
  room was at the same x shortly before. What changes $3E there was not looked up (open; a guess: the barrel of the half way). Such a room is not a side room: a
  rule that stopped counting it as near was tried and taken out again.
- **A room that is higher than wide** between its first place and its end (109): the way up counts four times, otherwise a shaft on the far side never looks nearer.
  When a level does not get on, the search now takes mostly any place or a new one (before: only under water).
- **Two players**: `tools/play.py --game --two team` (or `contest`) presses Start to the choice of players ($1C = $E047), Up or Down, Start, and checks $116D and $42;
  the recording has `PADS 2`, pad 2 stays untouched, and it ends at the first level's goal.
- **The last boss (104)**: a hit is his stage ($1539, slot $0C) coming to 5 (c/enemies2_king.c: stage 4 takes the hit and goes to 5), not ObjContact.
- **Short cuts.** The game has barrels and places that lead from the start of a level to its end; the search finds them, since they are the shortest way.
  `--nowarp` throws away a round in which the Kong gets from one part of the level to another far away.
- `tools/play.py` writes a chart of the places reached (build/scratch/play/cells<level>.txt) when it does not finish, and keeps the way to a logic frame that never
  ends (hang<level>.rec; none was met).
- `tools/playindex.py` writes build/play/INDEX.txt: for each recording the rooms, lives and Kongs lost, animals, states and object types. `tools/playover.py` makes the
  recording that loses all lives.

## Results (2026-12-25)
**31 of the 33 levels are finished from their start to the map with the level's mark set, by buttons alone; so are the six bosses 224-229 and the last fight (104).**
Not finished: 48 and 109. Each recording is entered as `LEVEL=n` does it (the one write at $8082AF); `game`, `team` and `contest` are from power-on with no write at all.
Each was played in Mesen2 (`tools/pclockstep.py --scenario play:<name> --shots every:400`): all memory after every logic frame, the beam, every pixel of the pictures,
and the recording's own claim (WANT). **49 of 49 identical** with the program built at 01:28 from the files published until then (runtime of 23:56, enemies2 of 00:12):
the 36 of the first round again against Mesen's kept logs (36 of 36), the 13 new or changed ones with a run of Mesen each.
With the readable C in place and without it (`tools/replaycheck.py --exe build/play/dkc1_headless --every 1 play<name>_1`, a fingerprint after every logic frame):
49 of 49 identical (42 recordings 264920 fingerprints, game 39817, level104 29957, the five second ones).
**Against Mesen2 with the readable C in place: not possible as a direct comparison.** The program refuses `NATIVE` with `--parity` ("readable C takes no console time"),
and with `--enhanced` its memory differs from Mesen's with and without the C (level224: logic frame 65 without, frame 1 with it; build/scratch/play/nativemesen.py).
So the chain is: Mesen2 = the program with the original's code (every frame, all memory), and that = the program with the readable C (every frame, fingerprints of
replaycheck, which leaves out what it says). That the C was in place there: the program's NATIVE lines (level224: 102 routines called, 18389 calls, 0 fails).
**A second seed**: a recording fixes every button, so Mesen's seed changes nothing in it. Instead the search ran again with `--seed 2 --fresh` for 22, 224, 1, 12 and
226: five other ways (`level<n>s2`), identical in Mesen2 and with the readable C.
A recording with a false claim fails: level 224 with `want 003E>00F5&003E<00FE` gave `FAIL the scenario did not get to its end: STEPFAIL 2464 step 3`.

| recording | logic frames | pictures | rooms (hex) | note |
|---|---|---|---|---|
| level1 | 4842 | 9/9 | 01 |  |
| level7 | 6884 | 17/17 | 07 |  |
| level10 | 7791 | 15/15 | 0A 33 80 | rooms $33, $80 and back |
| level12 | 5280 | 13/13 | 0C |  |
| level13 | 5670 | 11/11 | 0D |  |
| level18 | 6881 | 17/17 | 12 | an animal is mounted (state $16) |
| level20 | 5023 | 12/12 | 14 |  |
| level22 | 3653 | 9/9 | 16 |  |
| level23 | 6675 | 16/16 | 17 46 76 | two bonus rooms ($46, $76) and back |
| level24 | 8364 | 20/20 | 18 |  |
| level36 | 8361 | 20/20 | 24 |  |
| level39 | 6813 | 17/17 | 27 |  |
| level43 | 7960 | 19/19 | 2B |  |
| level46 | 2256 | 5/5 | 2E CC | by the barrel at x $01E0 that shoots into room $CC near the end (the search found it by itself) |
| level46ride | 6738 | 16/16 | 2E | the same level with `--nowarp`: the whole ride in the mine cart |
| level47 | 1961 | 4/4 | 2F BD | by a hidden short cut near the start (room $2F x $6D4D to room $BD x $987D): the level is not walked |
| level49 | 5904 | 14/14 | 31 |  |
| level54 | 7677 | 19/19 | 36 49 84 | rooms $49, $84 |
| level64 | 6541 | 16/16 | 40 |  |
| level65 | 6444 | 16/16 | 41 64 92 | rooms $64, $92 |
| level66 | 6553 | 16/16 | 42 |  |
| level67 | 7120 | 17/17 | 43 53 B2 | rooms $53, $B2 |
| level164 | 6165 | 15/15 | A4 |  |
| level165 | 6538 | 16/16 | A5 |  |
| level167 | 6075 | 15/15 | A7 |  |
| level206 | 5618 | 14/14 | CE D5 D8 | rooms $D5, $D8 |
| level208 | 7954 | 19/19 | D0 |  |
| level217 | 3937 | 9/9 | D9 |  |
| level224 | 2464 | 4/4 | E0 |  |
| level225 | 5382 | 13/13 | E1 |  |
| level226 | 3042 | 7/7 | E2 |  |
| level227 | 5363 | 13/13 | E3 |  |
| level228 | 7648 | 19/19 | E4 |  |
| level229 | 5441 | 13/13 | E5 |  |
| game | 39817 | 99/99 | 16 0C 01 BF 17 E0 D9 2E 07 | from power-on, nothing but buttons, as the map offers them: 22, 12, 1, 191, 23, the boss 224 (beaten at logic frame 28853; the island's map, then the next world's), 217, 46, 7; stops in 49 |
| team | 3951 | 9/9 | 16 | from power-on: two players as a team chosen in the menu (Up, $42 = 1), level 22 to its goal; pad 2 is plugged in and not touched |
| contest | 3695 | 9/9 | 16 | from power-on: two players against each other (Down, $42 = 2), level 22 to its goal by the first player |
| level34 | 11070 | 27/27 | 22 | under water; through the passage from zone 30 to 31 |
| level62 | 17789 | 44/44 | 3E | under water |
| level191 | 9456 | 23/23 | BF | under water; looks into zone 145 through its passage and comes back |
| level222 | 9253 | 23/23 | DE | under water |
| level104 | 29957 | 74/74 | 68 | the last fight: 8 hits (6, the false end at logic frame 24036 with its credits, 2 more), then Cranky's screen ($EE54) |
| level22s2, level224s2, level1s2, level12s2, level226s2 | 4487, 3124, 5327, 5281, 3500 | 11/11, 7/7, 13/13, 13/13, 8/8 | | second ways (`--seed 2`) |
| gameover | 4041 | 10/10 | 12 | five lives lost in level 18, then the game-over screen |
| animal222 | 4647 | 11/11 | DE | not finished: the part of level 222 in which the Kong rides an animal (state $30) |
Level 22: compared by the predecessor (3653 logic frames, 9/9 pictures) and again with the readable C.

### Not finished
| level | how far | what holds it |
|---|---|---|
| 48 (mine walkways) | room $8B, x $B32B of $C96A, after 800 + 900 s more | the same place as before; things of type $5C and $5A stand there (x $B360, $B490). Not looked at more closely |
| 109 (ice cave) | x $0611 y $6A1D of the end at x $02C8 y $6E2F, after 800 + 900 s more | the way goes up a shaft on the right (x $06E0-$0760), away from the end; with the way up counted four times it got from y $6748 to $6A1D |
| level47walk (47 without its short cut) | x $7684, after 800 + 600 s more | a pit; in the air beyond it things of type $4F (x $7670 to $7918). The place kept as nearest was the first frame of the fall into it (SpeedY just above $FD00); such places are not kept any more |
| game, from level 49 on | room $31/$82 x $4FA5 after 1100 s | platforms of type $39 that stand lower each (x $4EF8, $4F70, $4FE8). Alone (`level49`) the same level is finished; in the game the way differs from its first frames on |

The whole game (`tools/play.py --game`): the cursor is moved past the houses and finished levels by trying directions. Not reached in it: Funky's flight to an earlier
world, a second boss.

### Never played
- A takeover by the second player (states $53, $56), and the second player's turn in the contest: `team` and `contest` end at the first level's goal with pad 2 untouched.

### States of a Kong and object types that never ran
Before these recordings 19 states and 17 types had never run (docs/parity.md). The recordings reached state $16 (mounting an animal: level18), $33 (level12), $34 (level10)
and type $12 (level46); the second round's reached $3C, $3D, $3E (the end of a level under water), $4A (the swordfish lost) and the types $53 and $6B
(levels 191, 222, 62, 34 and `game`). State $55 (the Kong walks to the middle at the false end) ran in level104. What is left, with what docs/player.md says would lead there (read there, not proved here):

| state | would need |
|---|---|
| $4B, $56 | under water: dying there ($4B: "nobody found"); a takeover by the second player there |
| $53 | two players as a team, after a takeover |
| $07, $19 | thrown up (animation $16; message $40): no recording met what throws |
| $21 | the second Kong's animation $64 when a boss is beaten ($BEAEBA): the bosses were beaten with both Kongs, it did not run; open why |
| $45 | the cheer is over in a level that is no boss's ($BE8B5A) |
| $10 | not a state of a Kong: $B69EC0 sets it as the state of the cart |
| $08, $1C, $2D, $43 | docs/player.md: nobody found who sets them |

| type | would need |
|---|---|
| $03 $04 $07 $11 $13 $21 $2D $33 $3A $49 $4E $59 $5F $60 | in no level's list of the 229 (tools/playmap.py reads every list and the scripts of its entries). Whether code makes them was not looked up here |
