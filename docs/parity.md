# The program against the original in Mesen2
Tool: `tools/pclockstep.py` (read its head). Scenarios: `cfg/scenarios.json`, their steps: `tools/lua/steps.lua`. Levels: `docs/levels.md`.

## What is compared
After every logic frame: all of low WRAM ($7E0000-$7E1FFF, the stacks too) and where the beam is. Every 30: the rest of WRAM, VRAM, CGRAM, OAM, SRAM. `--shots every:n`: every pixel of the next complete picture. `--apu n`: the sound CPU.
**Nothing is excluded.** A logic frame ends at the instruction before one of the `wai` in build/logic_done.json. A screen whose `wai` is missing there is not compared at all, and nobody notices: that was so for seven screens until
2026-12-24 (title over water, game over, wrong cartridge, Cranky, Candy, Funky, language). Results from before that day's `make disasm` say nothing about them.

## What makes a run fail besides a difference
- A scenario with steps that does not get to its last step.
- A run that was asked for a level and was in it for fewer than 100 logic frames ($3E at the level's `wai`). With `level:n` and 2600 video frames a level is loaded only at logic frame 1860 or so: most of such a run is logos. Use `room:n`.
- A program older than build/logic_done.json.

## Many levels from one run of Mesen
`--scenario room:n --rooms 1-10`: Mesen keeps its state at $8082AF, where the level's number is changed, and begins each level from it. The program plays each level from power-on. One that fails is run again by itself.
Checked: level 3 taken from such a run and run alone: all 9047 lines (fingerprints, beam, pads) equal, 2026-12-24.

## How the game moves between screens (from the code; the frame routine is in $1C)
| $1C | what | on to |
|---|---|---|
| $BC9E | logos | title |
| $CC69 | title; its code of 5 buttons ($80F822) starts level $34 | file choice with start; else on by itself |
| $DA98 | title over water, second round without input | file choice, or the logos again |
| $F848 | choice of a file. $0581 line (0-2 files, 3 erase). Codes of 8, 8 and 6 buttons at $80F812, $80F82C, $80F83C set $056B bits 0, 3, 2 | players, or the map of a saved game |
| $FBFB | choice of a language. Not reachable: needs $0581 = 4, the cursor stops at 3 and all other stores are file numbers | |
| $E047 | one player or two ($116D, then $42) | map of the island |
| $E677 | map. $3E place, $40 where from. Places: $BCF47B which map (0 the island), $BCF57B/$BCF67B x and y, $BCF77B, $BCF87B, $BCF97B, $BCFA7B neighbour to the right, left, up, down. $7EFC00 + 4n: open ways, $7EF9FC + n: level to load, $7EFAFC + n: state | |
| $80A9 | level | |
| $EE54 | Cranky, places $EE-$F3; with $057D/0400 his words after the last fight, then level $5E | map |
| $F0F3 | Candy, places $FA-$FF: B saves, left leaves | file choice to look at, a button, map |
| $F592 | Funky, places $F4-$F9: B flies to the island's map, left leaves | map |
| $DEAC | game over ($0575, lives, negative) | title |

Out of a level: the Kong's state ($1029,x) $1E waits until the picture is dark and calls $B884B6, which knows from the flags ($1E15) whether this was a level, a bonus room or a boss. `leave` in steps.lua does just that.
Bosses: $E0-$E5 open the next world, $68 goes to Cranky and level $5E.

## Results (2026-12-24)
Memory and beam of every logic frame; pictures every 200 logic frames, where asked for. All of the table with one program, that of 14:32 (its code from before the src/ of 16:49), and 17 frame ends in build/logic_done.json.
The finished logs of Mesen2 were compared again with it. "identical" is the tool's OK. The 229 numbers (`room:n`) are in docs/levels.md; `goal:n` was run for the bosses $E0-$E5: 6 of 6 identical, 1434 logic frames and 7/7 pictures each.

| scenario | seed | result | logic frames | pictures | what it does |
|---|---|---|---|---|---|
| attract | 1 | identical | 4700 | not asked for |  |
| attract | 2 | identical | 4701 | not asked for |  |
| beat:224 | 1 | identical | 3138 | 15/15 | a boss is beaten: the Kong falls on it until the level ends and the island's map leads to the next world (after a lost life it is the boss's own map) |
| beat:225 | 1 | identical | 2968 | 14/14 | a boss is beaten: the Kong falls on it until the level ends and the island's map leads to the next world (after a lost life it is the boss's own map) |
| beat:226 | 1 | identical | 5342 | 26/26 | a boss is beaten: the Kong falls on it until the level ends and the island's map leads to the next world (after a lost life it is the boss's own map) |
| beat:228 | 1 | identical | 4577 | 22/22 | a boss is beaten: the Kong falls on it until the level ends and the island's map leads to the next world (after a lost life it is the boss's own map) |
| beatdrum:227 | 1 | identical | 4825 | 24/24 | as beat:n, for the boss that drops others: the Kong falls on those, not on it |
| beatlast | 1 | identical | 9909 | 49/49 | the last fight won by falling on him, then on by itself to Cranky; the Kong is protected between two falls |
| beatthrow:229 | 1 | identical | 4188 | 20/20 | as beat:n, for the boss that has to be hit with the barrels (type 24) of its arena |
| bonus | 1 | identical | 1938 | 9/9 | from the first level into a bonus room (2, hex) and out of it, on in the level, and out by the goal |
| candy | 1 | identical | 2607 | not asked for | Candy (places FA-FF): left alone once, then a save; back to the map |
| codes | 1 | identical | 1624 | not asked for | the three codes of the choice of a file: two players' choice, fifty lives, the music with select (on the erase line: elsewhere their buttons begin a game) |
| contest | 1 | identical | 3928 | 19/19 | two players against each other ($42 = 2; Down goes from line 0 to line 2): a life lost each, the turn changes on the map |
| contestload | 1 | identical | 1599 | 7/7 | a restart with that battery memory: the contest goes on with both players' games ($B895FC), then the first level |
| contestsave | 1 | identical | 1943 | not asked for | a contest that is saved at Candy's |
| cranky | 1 | identical | 5422 | 27/27 | Cranky (places EE-F3): all he says, back to the map |
| ending | 1 | identical | 20913 | 104/104 | level 68 (hex) is left by its goal: Cranky's words, then level 5E with the parade of the cast, to its own end ($81D5EA) |
| erase | 1 | identical | 1191 | not asked for | the game that candy saved is erased |
| funky | 1 | identical | 3501 | 17/17 | Funky (places F4-F9): left alone once, then his barrel to the map of the island and into another world |
| gameover | 1 | identical | 2291 | 11/11 | the last life lost by playing: game over, then the title again |
| language | 1 | identical | 1352 | 6/6 | the screen $80FB8F, a choice of language: the cursor cannot get to it ($0581 stops at 3), so it is FORCED by writing 4; then a game |
| load | 1 | identical | 1599 | 7/7 | a restart with the battery memory that candy left: the saved game goes on |
| pause | 1 | identical | 2071 | not asked for | pause and on in a level; a level that was won is left with select. Select needs bit 0 of the level's mark ($0583 + level, asked at $809B57), which the step leave does not set: it is written here (found by the area levelrun) |
| practice | 1 | identical | 1473 | 7/7 | the code of the title: level 34 (hex) |
| random | 1 | identical | 3942 | not asked for |  |
| random | 2 | identical | 4155 | not asked for |  |
| team | 1 | identical | 3368 | not asked for | two players as a team ($42 = 1; Up goes from line 0 to line 1) |
| travel:109 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:13 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:167 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:191 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:206 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:22 | 1 | identical | 3263 | 16/16 | through level n from its start, helped on (travel), with lives enough |
| travel:43 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:48 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:64 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:66 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| travel:7 | 1 | identical | 3263 | not asked for | through level n from its start, helped on (travel), with lives enough |
| water | 1 | identical | 7316 | 36/36 | no input: the title with water, which comes after the first round of the start |
| world | 1 | identical | 1491 | 7/7 | from the start to the map of the first world |

For `candy` and `contestsave` the log compared last was the one without pictures that gives the battery memory; with pictures they were 13/13 and 9/9 (program of 14:06).

## Levels played from start to goal (2026-12-25)
Recordings of buttons made by `tools/play.py` (docs/play.md has the table and the reasons for what is open), each played in Mesen2 with `--scenario play:<name>`:
31 of the 33 levels (the mine cart's twice: by its short cut and by the whole ride; the four under water), the six bosses 224-229, the last fight (104), the game
from power-on through fifteen levels with the bosses 224 and 225 beaten and the walks to the next worlds, Funky's flight back to the first world, two players chosen
by buttons (team, contest) as far as a level's goal, a takeover by the second player, the contest's second turn, a game over, a ride on an animal, and five second
ways: 52 recordings, each identical in Mesen2 (all memory after every logic frame, beam, every pixel of a picture each 400 logic frames) and with the readable C
(`tools/replaycheck.py --every 1`). The 49 of the night were compared with the program of 01:28, the three new ones and the longer `game` with that of 11:23.
Not finished: 48, 109, the walk through 47. With the readable C in place the program cannot be compared with Mesen2 directly (it refuses NATIVE with --parity; docs/play.md).

## Not reached by anything
Code log after `tools/cover.py --replays` with the 52 recordings in a cover build of 2026-12-25 13:03 (build/play-cover): 47381 instructions seen; with the 49 of the
night 47266; after the first round 46787; before the recordings (2026-12-24, 17:20) 45571 of the 51918 in src/.
- States of a Kong, of the 19 that never ran: $16, $33, $34, $3C, $3D, $3E, $4A, $53 ran in recordings. Still not: 07 08 10 19 1C 21 2D 43 45 4B 56
  (docs/play.md says for each what would lead there, or why no play can).
- Object types, of the 17: $12, $53, $6B ran. Still not: 03 04 07 11 13 21 2D 33 3A 49 4E 59 5F 60: in no list of the 229 levels; $07 and $4E are made by code
  that never ran, for the others no maker was found (docs/play.md).
- Screens: wrong console, wrong cartridge ($80EA43). The language only by force.
- Levels: see above. Bonus rooms and the way back were played in levels 10, 23, 54, 65, 67 and 206; the mine cart's ride is `level46ride`.
- Two players: a takeover under water.

## Sound CPU
`room:22 --apu 60`, 41 samples: registers 41 identical; RAM outside the echo buffer 40; echo buffer 21 (from video frame 180 on: known, LakeSnes, being worked on elsewhere).
Looked at byte by byte at video frames 180, 299, 300 and 301: the echo buffer is $DF00-$FEFF; outside it one byte differs in one of the four samples ($00BD at frame 300, equal again at 301), and of the registers only those the DSP writes itself (x8, x9: envelope and output).
`water --apu 100`, 76 samples: registers 76, RAM outside the echo buffer 74, echo buffer 26. The sound is reported, it does not decide OK or FAIL. **Out of date since 2026-12-25:** the sound is identical in every video frame and a difference is a FAIL (docs/sound.md, "Against Mesen2").

## How bosses are beaten here
`beat:n` does not play like a person: the step `stomp` writes the Kong's place above the boss, whenever the boss can be hurt ($109D clear), and keeps it protected between two falls ($16D5). Both sides get the same writes at the same frames.
What the boss does, his hits and everything after them is the game's own.

## Can the checks fail?
One finished log (`goal:224`) compared unchanged and then with one thing spoiled at a time, 2026-12-24:

| spoiled | result |
|---|---|
| nothing | OK, 7/7 pictures |
| one byte of the program's memory, in a place nobody uses | FAIL, names $1FFE00 |
| one beam time by 8 clocks | was printed, but counted as OK until this day; now FAIL |
| one pixel in the middle of a picture | FAIL |
| one pixel below line 231 | OK: Mesen's picture has 239 lines, the console shows 224; the rest is cut off |
| no picture in the log although asked for | counted as OK (0/0) until this day; now FAIL |
| the run was in another level | FAIL |
| the scenario stopped early | FAIL |

None of the results printed before that change had a beam difference or 0/0 pictures.

## Results that rest on one pad
Until 2026-12-24, afternoon, the random pad of tools/lua/random_input.lua and of pc/src/main.c took the lowest two bits of its generator, which only count 0-3. With RIGHT = 1 one pad was held for the whole run (seed 1: x and up; 2: b, right, y;
3: a, l, right, y; 4: down, right, y); without RIGHT four pads took turns. So these older results are true, but show far less than their frame counts say: `random`, all `level:n` (1, 5, 7, 22, 30, 60, 104), the lead's coverage of all levels and
the ccheck and playcheck runs of that day. Not affected: `attract` (no pad) and everything with steps (`room:n` and the scenarios): tools/lua/steps.lua has a generator of its own and takes the bits from 8 up.
The repaired line is not part of the key of a log with steps (tools/pclockstep.py, RND_LINE): there the prelude returns before it calls it.
