# An account of the cartridge's 4,194,304 bytes
What each stretch of the ROM is and how that is known. The list itself is `cfg/assets.txt` (address, bytes, kind, name; where the knowledge comes from; no contents), written by `tools/find_assets.py`.
The formats: [formats.md](formats.md). Nothing extracted (pictures, maps, sound, texts, dumps) is in git: all of it is in `build/assets/`.
State: 2026-12-24. Phase 4 of CLAUDE.md. There is no stage editor and none is planned.

## How the account is made
A byte belongs to the first of these that has it:
1. **Code**: the instructions of `build/disasm.json` (`make disasm`), seen running or inferred, and the tables of routines of `cfg/jump_tables.txt`.
2. **Data of a known format**: each reader `tools/data_*.py` says which stretches it can read (its function `claims`), following the game's own tables and pointers. A stretch that is sent to the picture chip
   as it is has no length in the ROM, and the code often sends more than it has: it is taken to end where the next known thing begins. `cfg/assets.txt` lists what each would run into (`# overlap`, 53 lines).
3. **Read by a play, format not named here**: `tools/data_watch.py` plays the game in a copy of the PC program (parity mode: the original's code alone) that notes every read of ROM by the processor,
   by DMA and by HDMA, and the instruction that did it. 349 plays: all 229 rooms and levels (4000 frames each, seed 1), the attract mode, the 67 recorded plays of menus, map, houses, bosses, ending
   (`build/lockstep/*.replay`) and the 46 recordings of whole levels, of a game over three levels and of a game over by the area `play` (`build/play/*.rec`, watched again on 2026-12-25; 52 names, since six of them were renamed after their first watching). Mesen2's log of data reads (`build/game.cdl`) is added.
4. **Never read**, in this order: all zeros; all $FF; looked at by hand (`LOOKED_AT` in `tools/find_assets.py`, each with what was seen); reads as a row of pictures of sprites; reads as instructions
   (rule below); lies directly behind something a play read; unknown.

`tools/find_assets.py` takes two seconds and writes the same file each time (`check_assets.py catalogue` runs it again, into a file of its own under `build/`, and compares). After a `make disasm` run it: the check only reads and is FAIL until then.

## The numbers
`tools/find_assets.py`, 2026-12-25, as printed:

```
cfg/assets.txt: 4574 lines, 53 overlaps, reads from 349 plays
code seen running                                      108160    2.58 %
code inferred                                           15346    0.37 %
data of a known format                                3772614   89.95 %
    sprite picture                          1760514
    map of blocks                            417312
    tiles of a screen                        312480
    packed tiles                             280544
    tiles                                    234348
    tiles or tile map of a screen            211801
    blocks of tiles                          143072
    sample                                    74067
    song                                      64735
    script that makes objects                 30920
    list of objects                           28128
    table                                     25994
    tile map of a screen                      24832
    tiles that take turns                     24576
    text                                      23995
    animation script                          18621
    palette                                   16049
    sequence of a screen                      10332
    HDMA table of a light                     10260
    sent with a picture, not shown             9796
    camera zones                               9077
    tiles of mode 7                            7616
    table of routines                          5490
    bananas                                    5004
    sound effects                              3626
    sound program                              3495
    box                                        3270
    script of the parade                       3175
    tiles of an object                         3136
    shapes of the ground                       2786
    letters                                    1536
    records of the parade                      1206
    list of bank $B6                            416
    banana pattern                              177
    passages between floors                     130
    header                                       80
    lists of steps                               18
read by a play, format unknown                          22583    0.54 %
not read, a few bytes inside such a table                1465    0.03 %
zeros, or filled with $FF                              136618    3.26 %
never read: pictures of sprites that no table names     47926    1.14 %
never read: looked at, what it is                       76605    1.83 %
    unused: tiles                             28361
    unused: tiles of 8 bits a pixel           25216
    unused: copy of the bananas' lists         6084
    unused: tile map                           3967
    unused: letters                            3231
    unused: copy of sprite pictures            3212
    unused: text                               3192
    unused: HDMA table of a light              2050
    unused: palettes                            480
    unused: animation script                    355
    unused: list of objects                     280
    unused: list of addresses                   177
never read: reads as code that the listing does not have     4819    0.11 %
never read: behind a table that a play read              3437    0.08 %
never read by anything, unknown                          4731    0.11 %
all                                                   4194304
```

So 92.89 % of the cartridge is code of the listing or data that a reader reads; 4731 bytes (0.11 %) are neither read by anything nor explained, and 3437 more (0.08 %) lie behind a table that a play read.

## What the checks prove
All in `tools/check_assets.py`; exit status 1 if anything fails. The judge is the original's code: translated, in the PC program's parity mode (which `tools/pclockstep.py` compares with Mesen2), and
for the unpacker Mesen2 itself.

| check | what is compared | result on 2026-12-24 (last line as printed) |
|---|---|---|
| `levels --later 300` | For each of the 229 rooms the program's memory at the end of the frame that loads it and 300 logic frames later, against the readers: every block of every set of tiles in VRAM, the unpack buffer in WRAM, every colour byte the loading routine sends, the tile map on the screen (map and blocks; the second map; a column or row still waiting in its buffer), the tiles of every object's picture (in VRAM or in the queue for the vblank), the letters spread to tiles | `229 levels, 0 problems` (14826586 bytes and words compared in 14 kinds, 0 differ; again on 2026-12-25) |
| `packed` | Each of the 13 packed blocks unpacked by `tools/unpack.py` against what the original's routine ($B8982F) leaves from $7E79FC on, in Mesen2 (`tools/lua/unpack_probe.lua`: length and CRC-32 of the whole buffer) | `13 packed blocks in the ROM, 13 unpacked by the original in Mesen2, 0 differ or were not seen` |
| `transfers` | Every different transfer by DMA from the ROM in all plays (source, bytes, register, VRAM address, sending instruction) must be one that a reader names: tiles of a picture of an object (first or second part), colours of an object, a block of a set of tiles, palettes, a piece of a screen, tiles that take turns, a script's tiles, a fill from a fixed address | `DMA from ROM in 349 plays: 14865 different transfers, 0 that no reader names` |
| `sound` | While a song plays, the sound memory holds the song's block and the effects where their heads say, and every sample of the common list and the song's list where the directory at $3200 says | `sound memory: 1177215 bytes of songs, effects and samples compared in 26 songs, 0 differ`; not met in any of these plays: song $1A |
| `texts` | Every text a play showed was read from its first byte on without a hole; letters and lists are read by different instructions | `texts in 349 plays: 76 read whole (2368 bytes; 0 of them with the byte behind unread), 11 read from the beginning but not to the end, 368 never shown; 0 bytes read as letters outside the reader's texts (and 1 behind a name, read along as the high byte of a word)`; credits 886 of 886 bytes, false credits 147 of 147 |
| `catalogue` | `cfg/assets.txt` has every byte once; zeros are zeros; code is what the listing says; a second run writes the same file; every DMA from ROM lies in data of a known format, or is listed with its reason | `account: 4574 lines, every byte once: yes; 123506 bytes of code as the listing has them`; `a second run of tools/find_assets.py: the same file`; no FAIL |
| `faults` | One wrong constant planted in a copy of each reader (19 faults in 9 files); the check named for it must fail | `19 of 19 planted faults found` (18 by a comparison, 1 because the reader stops with its own error) |

For `make test`: `tools/check_assets.py levels --later 300` (10 s when the dumps are in `build/assets/dumps`; much longer when they have to be made, two runs of the program for each room: not measured in one piece),
`transfers` (0.4 s), `texts` (0.4 s), `catalogue` (3.5 s). For `make test-long`: `packed` (13 runs of Mesen2, 3 min 55 s; without `--fresh` it takes what Mesen2 said last time from `build/assets/unpack_calls.txt`), `sound` (12 min 52 s), `faults` (15 s), and `tools/data_watch.py play --levels all --replays all --recs`
before `transfers` and `texts` (it skips plays it has; all 321 were not measured in one piece, the last 11 recordings took 1 min 22 s).

What the checks do **not** prove:
- Rooms are compared at two moments near their start. What a room shows further on is covered only by `transfers` (which data was sent) and by the plays behind it; no level was played from start to goal
  in the watching program except the recordings of the area `play` (46 recordings, `build/play/INDEX.txt`; whether each reaches its goal is `play`'s to say).
- Lists of objects, bananas, camera zones, animation scripts, scripts that make objects, sequences: the readers follow the same tables as the game and the stretches meet, but no check compares their
  content with memory here. The areas that own the code compare the routines that read them (`tools/ccheck.py`).
- 368 texts were never shown by a play (most of what the Kongs in the houses say, all French and German): their place comes from the lists, their end from the format.
- Song $1A in the sound memory: see "Song $1A" below. The content of songs and effects is checked by the area `sound` (`tools/spccheck.py`).
- Boxes of sprites: read from the tables, compared by `tools/ccheck.py loader`, not here.

## What the first full runs showed
Each of these was a difference between a reader and the running game, and each was settled by teaching the reader or the check what the game does; nothing is left out of a comparison.
- A colour has 15 bits in the picture chip; some palettes in the ROM have bit 15 set (level 98's).
- The layer that shows a level's map is the one whose register names the map's place in VRAM (table $818BE8), not always layer 1 (levels 65, 69, 97, 145 and others).
- A column of the map that the camera has just reached, and a sprite's tiles that were just asked for, are still in their buffer or queue at the end of the logic frame.
- Rooms 19, 20, 193-196 (in negative) write colours and two stretches of VRAM by loops in their loading routine; rooms 92, 94 and 104 get the letters spread over the tiles from VRAM $1A00 on, over the
  bonus sign's tiles; the rooms of level $2E (46, 56, 204) have a second map at VRAM $7800 that overwrites a plain block of their set of tiles; in rooms 92 and 94 the map is only the far layer's source.
- The queue for the vblank also carries tiles that a script names for a new object (command $94), six blocks without a head between the pictures.
- A screen may load the samples of one song number and play another; the first logos load four samples alone; while the sound chip is stopped, memory is between two songs.
- A group of objects (kind 5 of a list) begins with 8 bytes that the game skips; the reader had taken them for the end, and the groups' entries for unknown data that `MakeOneOfGroup` reads.
- The instruction that writes a level's name reads each letter as a word, so one byte behind each name; the scroller of the credits reads two bytes behind the last line.
- The check `texts` fell over a kind of the catalogue added later, and so its two planted faults counted as found by the crash; one of them was not found once it ran. It now names the nine instructions
  that fetch letters and demands that they read nothing but texts; both faults are found by that.

## Stretches nobody reads
`tools/find_assets.py --holes N` lists the unexplained ones of N bytes and more. Looked at one by one, from the largest:

| address | bytes | what it is | evidence |
|---|---|---|---|
| $EF83EA | 25216 | tiles of 8 bits a pixel: the rest of a larger picture for the title, probably an earlier one | on the 64-byte grid of the title's tiles ($EF0700), inside the length that set 17 of tiles still names; drawn so (`build/assets/tiles/zoom_EF8400_8.png`) parts of a picture show: a Kong's face, a butterfly, leaves |
| 15 stretches in 15 banks | 47926 | pictures of sprites that the table $BBCC9C does not name | each reads as a row of pictures in the format of formats.md 6 that fills its gap (`chain` in `tools/data_sprites.py`); not drawn and looked at one by one |
| $E81480-$E87A49 | 26058 | probably tiles that nothing sends: of 8 bits a pixel at first, of 4 bits later | one stretch with runs of zeros in it. Drawn from $E80EC0 on the grid of 64 bytes the first rows show smoothly shaded surfaces (`build/assets/tiles/zoom_E80EC0_8.png`); drawn with 4 bits a pixel the later part shows pieces of a leafy texture on the 8 x 8 grid (`zoom_E84000_4.png`). Not a packed block, not sprites, not sound, not text, not code; no 12 bytes of it stand anywhere else in the ROM; nothing points to it. Its beginning ($E80EC0-$E8147F) is sent along by the choice of language behind the letters, and the table of shapes of map 13 points into it |
| $B8DEB7 | 6084 | a second copy of the data before it | the 4796 bytes from $B8CBFA on (lists of bananas, patterns, the tables behind them) once more, then the last 521 and the last 762 bytes before $B8DEB7 once more; 5 bytes differ. Probably what stood in the makers' buffer when the bank was written. No table names it |
| $81F405 | 2702 | text: the last lines of an older copy of the credits, then the credits in French and in German | read as text (`build/assets/texts/nobody_reads.txt`); the code names only $81F08F-$81F404 and does not ask the language |
| $E5F43B | 2943 | probably a tile map | words whose high byte is below $20, behind the piece that $80E9F6 sends |
| $CA7701 | 2303 | tiles: the rest of what lies behind picture 11 of the map | drawn with 4 bits a pixel (`build/assets/tiles/zoom_CA6561_4.png`) it goes on as the 4512 bytes before it, which are sent with the picture and not shown: pieces of a picture, probably an earlier one of that map |
| $81A3CF | 2050 | an HDMA table of a lamp's light that no code names | the second of six in a row, same length and layout as the five that are used |
| $E9DD2D, $E9DCDC | 1583, 64 | a second set of letters; four more letters of the first | drawn and looked at (`build/assets/tiles/zoom_E9DCDC_2.png`) |
| $CC0010 | 1584 | a third set of letters, never loaded | drawn with 2 bits a pixel from $CC0000 (`build/assets/tiles/zoom_CC0000_2.png`): 100 letters of 16 bytes with a shadow, capitals, small letters, digits, accented letters. Nothing points to it |
| $EFE67E | 3212 | a second copy of five pictures of sprites | byte for byte the 3212 bytes at $EF775E, zeros between the pictures included; the table names the first copy |
| $E700E9 | 1461 | **not determined**; probably tiles | between two blocks of plain tiles; a third of it zeros, equal bytes at distance 2; drawn with 4 bits a pixel thin scattered lines; no copy elsewhere, nothing points to it |
| $B9E145 | 480 | probably palettes that nothing loads | 90 % of it stands in pieces of 16 bytes and more in palettes that are loaded |
| $BEEF57 | 355 | probably an older copy of animation scripts | 322 of its bytes stand in the scripts (222 at $BEC222) |
| $D4E752 | 1024 | probably a piece of tile map | words with a small high byte, between the two blocks of set 14 |
| $BD.. (9 stretches) | 280 | groups of objects that no entry of a list names | each reads as a group: 8 bytes 0, entries of 8 bytes, the end |
| $D2AD7A | 492 | ten greetings of Cranky that no list names | read as text |
| $82FD00 | 177 | a list of 59 addresses of 3 bytes | the first in bank $81; 3 are beginnings of instructions: probably left by the makers' tools |
| 54 stretches | 4819 | code that the listing does not have | see "For the listing" |
| $90F4B4 | 524 | **not determined**: the same 10 bytes of a sprite's picture ($C01090) many times, between runs of $FF | |
| $D7610A, $BCB3EE, $BFFF94, $B8CAE3 | 256, 200, 108, 106 | **not determined** | not looked at further |

"Behind a table that a play read" (14820 bytes) says only where a stretch lies: it may be the rest of that table, which a longer play would read (the paths of the flying enemies at $B68BDC-$B69386, the
sine table at $81CCEE), or something else that happens to follow. The small rest (under 120 bytes each, 2274 bytes in banks $80-$BF) was not looked at one by one; in bank $BE it is mostly single bytes
behind animation scripts (a 0 behind a command $81 with its address, a command $80 behind a jump), in $BC and $BF gaps between tables and routines.

Read by a play without a format named here (21885 bytes): tables that single routines index; the account names the routine that read each (`read by the CPU in <name>`), and the areas' documents
describe them. The largest: what `CopyToVram` sends behind a screen's piece (7104), the shapes' neighbourhood read by `ShapeAt` (1434), tables of `BeginBananas` (1188), `tbl_B6E821` (992),
`PrepareEvening` (960), HDMA tables of `LinkToTheRight` (864), `RunWeather` (833), `WavingTitleFrame` (773).

## What the recordings of whole levels changed
On 2026-12-25 the 46 recordings of `play` were watched again (28 plays more than before). Of what the account of 2026-12-24 called never read, the plays now read: 149 of 30917 bytes of the unknown rest
(136 of them at $B68B16), 483 of 14820 bytes behind a table that a play had read (the paths of the flying enemies at $B68BDC-$B69386 and their neighbours), 56 of 1486 bytes inside tables, 10 of the
zeros (single end bytes of scripts). Nothing of what was called unused, of the pictures of sprites without an entry in the table, or of the code-like stretches was read.
The larger part of the fall of the two figures (unknown 30917 -> 4731, behind a table 14820 -> 3437) comes from looking: the stretches of the table below that got a name on that day.

## Song $1A
Since 2026-12-25 compared: `tools/spcmem.py` (line `sound-song1a` of `make test`): 44520 bytes of the song, the effects and the samples, 0 differ. What follows is the state before that.
`$80E269` asks for it: when the map is entered and bit $0010 of $057D is set and bit $0002 (Funky's barrel) is not, the map starts with song $1A (564 bytes, 4 seconds) and not with $0C. Bit $0010 is set by
`MarkLevel` ($BCB931) when a level is finished whose mark in `LevelMarks` was not set yet: the short tune of a level finished for the first time.
The recordings of `play` that finish a level do ask for it: watched alone, `level1`, `level12`, `level22` and `game` each read the song's entry in the table $8AB15E (by $8AB1D9) and the head of its block
(by $8AB4F3), and the block is read whole. The rooms and the recordings of the screens in `build/lockstep` never finish a level for the first time and go back to the map: `goal22_1` ends in the level.
`check_assets.py sound` cannot look into the sound memory of a recording of `play`: the program prints the sound memory only when it plays a file of `build/lockstep` (pc/src/main.c installs the hook for
`APU_DUMP` only there). So song $1A is asked for and uploaded in plays, and its bytes in the sound memory are not compared. That needs `APU_DUMP` to work with `REC=`.

## For the listing
Where this account and `src/` differ, for the lead (`cfg/` and `make disasm` are the lead's):
- **Code that the listing does not have** (kind `never_read:_reads_as_code`, 54 stretches, 4819 bytes): no play ran it and no table leads to it, so it is probably dead; but the listing has these
  bytes as `.incbin`. The rule: from one of the first four bytes on at least 90 % of the stretch decodes as instructions without `brk`, `cop`, `stp`, `wdm`, no call or jump to an address that is not an
  instruction, and at least one return or one call into the listing. The larger ones were disassembled by hand: $BCACA2 (942, asks the bits of the pads $0502 and $0506 one by one: probably a tool of the
  makers), $B89B93 (611) with $B89E9E (252), $B6FDB0 (412, from its second byte), $80FE51 (351), $BFAE37 (330), $BFC5A5 (242), $BE9BF5 (165), $B9AC8E (137), $BFB040 (126), $80894D (103, a vblank
  routine like those of table $80C56C). The full list: `grep reads_as_code cfg/assets.txt`.
  **Widths and pointers** (2026-12-25, without the three stretches that enemies2 has settled: 51 stretches, 4360 bytes): 49 decode whole from their first or second byte (one from its fourth), all with
  16-bit A, and with 16-bit X and Y wherever the bytes decide it; $80FE51 decodes 87 of 351 bytes (8-bit A) and $B89B93 472 of 611 before a call to an address that is no instruction. No instruction
  of the listing and no table of routines names any address in them (jsr, jmp, jsl, jml, words in tables of routines, 3-byte addresses); 35 addresses are named only by calls and jumps from other
  stretches of the same kind: dead code that calls dead code ($BCACA2 calls 24 routines of its own and $BDF69F, $BDF6AA; $BFAE37 calls $BFACE7). Lines in the form of `cfg/entries.d`, the unnamed ones
  as comments: `build/scratch/assets/entries_proposed.txt` (made by `build/scratch/assets/codelines.py`). Entering them would only turn `.incbin` into instructions that nothing reaches.
- **Code that a play read as data**: none that speaks against the listing. Read were: the first routines of banks $80 and $81 by two DMAs that send more than their picture has (Candy's screen, the
  island's picture of the map); bytes of bank $80 by `FetchWideMapRow` (the known bug of the levels with two maps); one byte before each animation script by `AnimNextStep` (it reads a word from the
  place before the step: 95 bytes, mostly the `rtl` of the routine before); the byte behind the end of a table at 20 places; 14 bytes at $BFFCBA by `MoveWithGround` and 4 at $B68462 through `tbl_B68378`,
  which their areas should look at.
- **Scripts**: 11 sequences of screens end with a record of 6 bytes, and the walker marks two bytes of the routine behind (`# overlap`, code of bank $BC against `sequence_of_a_screen`).

## The PC program's data: a proposal, not built
As in the sister project: at its first start the program could take everything but the code that was seen running out of the player's ROM and keep it as files; `cfg/assets.txt` already has what that
needs (each stretch with a kind and a name that can serve as a folder and file). Before that is worth doing: the unknown rest above has to be kept as it is (a play may still read it), and code that
is only inferred or only "reads as code" must stay in the files until it has been seen running or is known to be dead. This is the lead's and the user's decision; nothing of it exists.
