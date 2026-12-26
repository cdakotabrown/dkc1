# Screens outside the levels: $80B600-$80FFFF
C: c/screens.c (shared, actors), c/screens_draw.c (texts, saved games, title over water), c/screens_levels.c (parts of the levels). Names: cfg/labels.d/screens.txt, cfg/ram.d/screens.txt. Logos, intro, title, choice of game and of players, the map, Cranky, Funky, Candy, game over, two warnings.
A screen consists of a routine that sets it up with the picture off, and of a frame routine in `$1C` that the NMI jumps to (docs/kernel.md). The frame uploads first, then works, then spins at a `wai` of its own.
Neither of the two returns: a screen is left by `jmp` to the next one. "read" = from the code only, "seen" = watched in the program.

## Flow
| screen | set-up | frame | wai | shows | goes on to |
|---|---|---|---|---|---|
| logos | $80BA4E | $80BC9E | $80C0D4 | the two makers' logos; frame $01A0 loads the music | intro, seen |
| intro | $80C963 | $80CC69 | $80CEDD | Cranky with the gramophone, then the Kong with the radio. Ends at frame $0630 or with Start | first time: title. Later: Start -> choice of game, none -> title over water. seen |
| title | $80F302 | $80F387 | $80F3D1 | 180 frames, only once after the start | copyright, seen |
| copyright | $80F228 | $80F29C | $80F2FF | 112 frames | Start was pressed: choice of game; else intro. seen |
| title over water | $80D478 | $80DA98 | $80DB35 | the title again, with effects made by HDMA, until frame $05A0 | any of A B X Y Start: choice of game; else intro. seen that it runs |
| choice of game | $80F6BF | $80F848 | $80FB8C | three saved games and "erase". Also Candy's screen when she saves | saved game: the map; empty one: choice of players; 1200 frames without a button: intro. seen |
| choice of players | $80DF31 | $80E047 | $80E128 | one, two taking turns, two together | the map; 1200 frames without a button: intro. seen |
| map | $80E12B, $80E1BE | $80E677 | $80E8BE | the island ($02 = 0) and the maps of its worlds | a level ($808070), another map, Cranky, Funky, Candy. seen |
| Cranky | $80EA57 | $80EE54 | $80EF8A | places $EE-$F3; what he says is picked at random | Start, or the end of the last page: the map, or the ending (below). A, B, X, Y: next page |
| Funky | $80F3D4 | $80F592 | $80F6B6 | places $F4-$F9 | B: into his barrel, then the island with $0002 in $057D; left: the map |
| Candy | $80EF8D | $80F0F3 | $80F225 | places $FA-$FF | B: the Kongs jump into her barrel, then the choice of game, to save; left: the map |
| game over | $80DE2E | $80DEAC | $80DF2E | seen after losing the last life in level $16 (number of lives changed in memory) | a new press of a button: intro (seen); or in the game for two in turns the other player's map |
| choice of language | $80FB8F | $80FBFB | $80FC8A | three languages | choice of game. No button leads here (read): "Never used" |
| wrong cartridge, wrong console | $80E9D1, $80E999 | $80EA43 | $80EA54 | | stays for ever, read |

`$28` counts the frames of every screen; most of what happens is tied to its value. `$051B` = $82 starts the fade to black (one step every 2 frames), and `$051A` = 0 is then the sign to leave.

Stack: $80DA98, $80DEAC, $80EA43, $80F848 and $80FBFB set it to $02FE, inside the buffer of sprites; what is left below it lies in the sprites 54-63. None of them can be visible: these five screens show no layer of sprites
($212C/$212D = $0001 or $0005), and none of them sends the buffer to OAM. The next screen's first frame (map, intro) does send it as it is, the bytes that the NMI pushed included; that frame is black ($051A = 0), and its sprites are built
before the second one. (Seen: $02F5-$02F8, the X and Y that the NMI pushed, and $02FB, the flags, arrive in OAM as bytes of sprites 61 and 62 in the first frame of the map and of the intro, with $051A = 0.)
What the C says about that frame (c/frames_intro.c, c/frames_map.c, c/frames.c): the set-up after such a screen still runs with the stack at $02FE and ends in the `wai` of $80C223, so the NMI pushes
its X, Y and flags to $02F5-$02F8 and $02FB. X, Y and the flags there are what the last routines of the set-up happened to leave. Until 2026-12-24, 22:33 the C of these set-ups did not keep them, and these five bytes differed between
a play with the C and one without, in every play that came to the intro or the map from one of the five screens (waving title, game over, warning, choice of game, language): six of Mesen's
recordings, in one logic frame each (load 1014, contestload 1014, candy 2578, contestsave 1914, gameover 2247, water 5471), none of them a multiple of 5, so tools/replaycheck.py did not see it.
Now the C leaves what the original leaves: start_screen ($80C20B) the flags of its `lda #$B1`; the intro's set-up X = $0201 (its last `$400C,x`), Y = $00A0 and carry clear (the last
LoadPalettes); the maps' set-up X = $0600, Y = 0 (the loop of tiles at its end) and the carry that the placing of the marks leaves (place_marks, c/frames_map.c). With a fingerprint in every logic frame all recordings are identical
(docs/frames.md, "Checked by").
The first frame sends the buffer as it is (`$420B` bit 0 before anything else) and then writes `$051A` to `$2100`: 0, because both set-ups write $0300 or $0200 to `$051A/$051B` (brightness 0, and the fade
towards bright begins: `$051B` runs, `$051A` is still 0 in that frame). The same frame builds the sprites anew ($80C91E), all 128 of them, before the second frame sends them. So: one frame, black, sprites 61 and 62.

## Memory
| address | name | meaning |
|---|---|---|
| $02 | MapShown | 0 the island, else a world's map: table $BCF47B by place |
| $3E, $40 | place, place before | while the map is shown. $70-$73 are bends of a way: the Kong walks on by himself (table $80D13C: for each bend two pairs "from, to") |
| $42, $44 | mode, turn | mode 1: together, 2: in turns. `$116D` = 0, 1, 2 is the line of the choice and becomes `$42` |
| $0525 | sound data for all music is in the sound CPU | |
| $0563 | the level that was entered from the map last ($80E801); leaving a level without finishing it goes back there ($809B77) | read |
| $0567 | language: 0 English, 4 French, 2 German, index into the tables of texts | from the battery memory, $B8932D |
| $0569 | $0001 the copyright was shown once, $0002 Start was pressed in intro or title | |
| $056B | codes that were entered: 1, 2, 4, 8, see below | |
| $056D | frames without a button, up to $04B0 | |
| $0579 | bit $0001: both Kongs are there | read |
| $057D | see "What the map and the shops tell each other" | |
| $0581 | line in the choice of game: 0-2 the games, 3 erase, 4 language | in $6C: erasing is switched on |
| $1DF5-$1DFD | scratch: logos: place and age of the sparkles; Cranky: frames of the speech's page, page, bytes of the list; map: the last button and how long it still counts (32 frames) | |
| $1B41 | list of the pages that Cranky speaks, ends with 0 | |

### What the map and the shops tell each other: $057D
All read, except where a scenario is named below. $0001 Cranky says something else first (once). $0002 the Kongs fly in Funky's barrel: no walking, no two Kongs. $0004 the way led out of the map: the next map keeps the actors and moves them over by 256 pixels.
$0008 set after a level ($80814E). $0010 no wait before the first step on the map. $0020 the choice of game is there to save. $0040 the turn changes: the map leaves by itself. $0080 redraw (set by a sequence of the actors, $BCDA55, read). $0100 Funky, $0200 Candy have said their greeting. $0400 Cranky speaks the end of the game.
In the intro the same word is the place in a code: a code tried there and broken off leaves it at 0, one that is under way when the intro ends does not (open whether that matters).

## Actors
The screens use the same tables as a level's objects, 26 entries, index 0-50 in steps of 2. `$80CEE0` calls for each one with a kind the routine in table $80CF02 (15 words, index = kind); then $80C91E makes sprites. A script at $BCxxxx animates (`$BCEFCA`).
| offset | meaning |
|---|---|
| $0B19, $0BC1 | X, Y in pixels; Y counts upwards |
| $0DB9, $0E21 | their fractions |
| $0E89, $0EF1 | speeds. $80D036, $80D0D4 and $80CFE2 count in 1/2048 pixel a frame, $80D0A0 in 1/1024 |
| $0F25, $0F8D | where to stop; for falling actors $0F8D is what the speed loses each frame |
| $0D45 | kind |
| $1105, $1139, $116D, $10D1 | animation, the one that runs, place in it, frames left |
| $0C69, $0D11, $0B8D | attributes, picture, depth |

| kind | routine | does |
|---|---|---|
| 0 | | nobody |
| 2 | $80D46C | nothing |
| 4 | $80D466 | animation only |
| 6, 10 | $80D454, $80D442 | falls; the two are the same code |
| 8 | $80D426 | falls, but it is always actor 0 whose speed changes |
| 12 | $80D40A | falls and drifts to a goal; at most 16 pixels a frame |
| 14 | $80D46D | 36 pixels above actor 0 |
| 16 | $80D14C | the Kong on the map |
| 18 | $80D353 | the second Kong: starts 12 frames later and stops beside the first |
| 20 | $80CF9A | jumps aboard: falls until it is as low as actor 2, vanishes, and gives that one a push down |
| 22, 24 | $80D011, $80CF71 | bobs up and down around a height ($0190-$0194, $0178-$017C): what hangs in the air at Funky's and at Candy's |
| 26 | $80CF69 | drifts sideways |
| 28 | $80CF20 | walks out of the picture to the left, the legs as fast as the way; then the screen fades |

A step on the map: speed = (goal - place) * 32, so that every way takes 64 frames, whatever its length (seen).

## The map
Tables by place ($00-$FF): $BCF47B map, $BCF57B X, $BCF67B Y, $BCF77B, $BCF87B, $BCF97B, $BCFA7B the place to the right, left, up, down. `$7EFC00` has 4 bytes for each place: the places a way is open to; a direction works only if its target is among them.
Tables by map (13): $80E13C picture, $80E170 tile map, $80E1A4 palette, $BCF412 list of the places that get a mark. `$7EFAFC` holds a byte for each place that picks the mark's picture (0-4 and more).
Leaving: places $E6-$E9, $EC, $ED are the worlds on the island and become the first place of their map (`$80E872` and on; Funky's barrel uses $80F6B9 to go back); $EA is level 1.
The marks and names: $B8A02A writes the place's name, $BCF15C draws the open ways, others' areas.

## Texts of the three relatives
`$80E8E6`: X = text in bank $D2, A = VRAM address of the first line. Bit 7 marks the last letter of a line, 0 the end. A line is centred: whole tiles by the address, half a tile by the HDMA table at $0687 ($0000 or $FFFC, one entry of 10 bytes for each line). A text of one line
goes into the second one. $80E8C1 clears the lines. Every 256 frames (Cranky: 384) the next text; brightness of the letters comes up and goes down with `$28`.

## Codes
Lists of buttons at $80F812 (8), $80F82C (8), $80F83C (6) for the choice of game and $80F822 (5) for the intro; each button must come new, and a wrong one starts again. All four were entered in the program on 2026-12-24 and did what stands here.
| bit of $056B | list | effect |
|---|---|---|
| 1 | $80F812 | in the game for two together the other player's Select, and on some occasions A, counts as well ($BFB2DB): he can take over. That place asks for "not 0", so every code does it (read). It also switches erasing on |
| 2 | $80F822 | leaves the intro for room $34, a round through the bonus rooms ($80CE41) |
| 4 | $80F83C | a new game begins with 50 lives instead of 5 ($B883ED) |
| 8 | $80F82C | test of music: Select plays the next of 27 pieces ($80F94C, number in `$7A`), and 1200 frames without a button no longer end the screen |

A code that contains the button for "yes" can only be entered on the line "erase", since on the others the game would begin.

## Checks of the hardware
$80E964: the battery memory must repeat after 2 KiB (docs/ROM.md), checked before each map. $80E98D: bit 4 of $213F, a console for 50 Hz, checked before the intro; it is read through `$2027,x` with X = $0118 (probably to hide it).
Both end at $80E9EA with their own text and never leave.

## Bugs of the original
- $80D426 (kind 8) changes and limits the speed of actor 0 instead of its own.
- $80BD10 loads bank $1526 into X; only $26 is used, and it is the mirror of $E6: works.
- $80C226 fills with the zero that it finds inside its own code ($80C233).
- $80B8A8 writes its last entry with an index that already points to the next group: line 201 of the table is never set, and entry 209, which nothing shows, gets the value.
- $80E8E6 looks for the end of one more line behind each text and writes one entry too many into the HDMA table.
- $80CC69 and $80BC9E (the frames of the intro and of the logo) store A into `$4318` without loading it: it holds $8F from the NMI and above it what the code before the `wai` left ($04 or $CC in the
  intro; in the logo the fade's byte `$051B`). The register belongs to DMA channel 1 and is not used by the transfer that follows: no effect.
- $80E964 adds 1 to the word at $306859 and compares $306059: right for the mirror. But on a cartridge that fails, the word tried stays one too high (it is only put back when the test passes).
- (taken back on 2026-12-24, 22:30: "$80FBFB, language: Up goes down the list". The buttons were named the wrong way round in the C: $0800 is Up, $0400 Down. Up goes to the line before and stops at the first; Down or Select to the next.)
- $80E047 (choice of players): Down or Select takes 1 from the line number and goes round, Up adds 1. The lines stand on the screen in the order 0, 2, 1 (one player, contest, team: layer 2 is moved by -1, -25, -17 lines, $80E03E), so Down does go down. With no second pad ($14F9 not 0) the line stays at 0 (seen: no button moves it).
- $80BEFF and $80BF08 (logo, the grey colours): the third part is multiplied with A 16 bits wide, so $211D and $2136 are written and read too; probably without effect: the upper byte written is 0.

## Never used
- Choice of the language $80FB8F: line 4 of the choice of game, but down stops at line 3. With 4 written into $0581 it works (seen): English, French, German; it is kept in the battery memory ($B892E2).
- $80E9B5-$80E9D0: a third warning like the two others, nothing jumps there. It would send the tile map at $E5E8BB ($380 bytes, nearly empty; docs/assets.md). Proposed as an entry
  (cfg/entries.d/screens.txt, `UnusedThirdWarningScreen`), in the listing since 2026-12-25; C: `unused_third_warning_screen` (c/frames_menu.c), 9 instructions, the shape of $80E999.
- $80FE51-$80FFAF: the end of the bank holds a piece of an older version of the routines before it.
- $80DABC: $7FFC, where nothing answers, is compared with $8000; the brightness is written twice.
- $80F6F0: the choice of game sends one byte of its tiles and then all of them from the start; so do the maps with their tile map ($80E45C).

## Parts of the levels
They lie in this range but belong to a level's frame. C: c/screens_levels.c.
- $80B600-$80B75F is the end of a routine that begins before the range (levelrun's). $80B760 and $80B79F: the light flickers (kinds of level 2, 5, 6 in `$32`). $80B8A8: a table of scroll values that lean around the place `$DD`; the slope takes over the low byte that
  happens to be in `$4C`, and the carry of the comparison at the end of the loop: 1/65536 pixel, not visible.
- $80C288-$80C52F: the camera of levels that go up and down, numbers of 32 bits in 1/256 pixel. The Kong stands in the middle ($80C3ED) or the camera looks ahead ($80C456). It gains 1/8 pixel a frame towards the goal, its limit follows the Kong's own speed, 1 to 4 pixels a frame.
  $80C3ED adds a carry that nobody has cleared: 0 with $056F = 1 or 2.
- $80C56C: for each level two routines of levelrun's, 4 bytes.

## Not in C
Nothing of this range (tools/left.py: screens 0 left). The set-ups and frames of all screens, the two that call and move the Kongs on the map and the two checks of the hardware,
which wait for a frame, never return, or throw away their caller's return address, are C of the kind `GO` since 2026-12-24: c/frames_*.c, docs/frames.md.
RunActors ($80CEE0) is in c/screens.c; a Kong that leaves the map makes it return `false` up to the map's frame, which is over then.

## Checked by
2026-12-24, 52 routines:
- tools/ccheck.py screens with 14 replays of the screens and levels 1, 34, 43, 54, 60, 62, 64, 98, 171: 44 PASS, 3 FORCED, 2 WEAK, 0 FAIL, 3 NODATA; 1646 of 1649 instructions. The 3 FORCED (time and percent, big digits, divider) are called by C there;
  checked alone they PASS with real calls (4, 32, 16). $80C3B7 and $80C3D2 (NODATA for the same reason) and $80D46C change no memory: WEAK alone. $80D46B is never called: kind 0 is skipped.
- tools/results.py: 0 of 52; 14 have no known caller, so it says nothing about them. tools/ccov.py: 1 of 562 lines never run, the "none is free" of $80E65B (the map's set-up leaves free actors; read only).
- tools/playcheck.py --only screens: 13 of 13 plays identical, 5700 fingerprints. That reaches only the attract mode and the levels. Replays with and without the C, a fingerprint in each frame: candysave, contest, load, load2, gameover differ in one frame each, in OAM alone (see "Stack");
  funky, erase, codes1, language, ship identical.
- A planted fault in each of the three files was found.
- The program was not compared with Mesen2 on these screens here; that is parity's work (docs/parity.md).
- Lead, 2026-12-24, with the check that aims at limits: 16 recordings and rooms 34, 54, 61, 64, 171: 0 FAIL, 1605 of 1649 instructions run in compared calls. The other 44 were read against the listing and are right: $80FD19-$80FD57 (a saved contest while another
  is being written over), $80E66D, $80B7F4, $80B808.
- The replays were made by hand with places, lives and actors changed in memory, not by a play from the start. Saved games in them have 0 minutes and 0 percent; other numbers were only compared with invented values.

## Open
- $0565: probably the number of a level ($16 while level $16 is played, seen; $5E after Cranky's last words), which an object of bank $B6 takes over ($B6C4F8). What for is open.
- The third warning, never used, was only read. The two others were shown and compared in a private build that names a console for 50 pictures or a battery memory without mirror (docs/frames.md). So was the turn that changes after a game over in the game for two in turns.
