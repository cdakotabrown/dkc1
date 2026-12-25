# The formats of the cartridge's data
For each kind of data: where it lies, how it is found, its fields, who reads it in the game, and the reader in Python. What an area's document already describes is linked here, not repeated.
All readers are `tools/data_*.py` (shared parts: `tools/data_rom.py`); they write pictures, texts and sound only into `build/assets/`. How much of the ROM each kind takes: [assets.md](assets.md); every stretch with its
address: `cfg/assets.txt`. Numbers with $ are hexadecimal. An address in banks $80-$BF means the same byte as in $00-$3F (upper half) and $C0-$FF; DMA and the unpacker read data through banks $C0-$FF.
"Checked" names the check of `tools/check_assets.py` that compares the reader with the running original; "read" = from the code and the data only. The checks (results: [assets.md](assets.md)):
`levels` (the program's memory in every level against the readers), `packed` (Mesen2's unpacking), `transfers` (every transfer by DMA from the ROM that a play made must be one that a reader names:
source, bytes, place in VRAM), `sound` (the sound memory), `texts` (what the plays read of the texts), `catalogue`, `faults`.

Two things hold for nearly everything that is sent to the picture chip as it is:
- **Nothing in the ROM says how long a piece of data is.** The length is in the code or table that sends it, and that length is often **more than the piece has**: what follows in the ROM goes along to VRAM
  and is never shown. So a plain block is taken to end where the next known thing begins; `cfg/assets.txt` lists what each would run into (lines `# overlap`).
- A DMA does not leave its bank: an address that runs over $FFFF goes on at $0000 of the same bank.

## 1. Packed tiles
[loader.md, "Packed tiles"](loader.md): 64 words of dictionary, then commands (copy bytes, run, copy from the output, word of the dictionary), 0 ends. 13 blocks, 280,544 bytes packed, 329,408 unpacked.
Only tiles of levels are packed; no map, no picture of a screen, no sprite. Read by $B8982F / $B89833 (`unpack` in c/loader.c) into $7E79FC. Reader: `tools/unpack.py`.
Checked: `check_assets.py packed` (Mesen2, the whole buffer of each of the 13) and `levels` (VRAM and the buffer in WRAM in all levels).

## 2. Sets of tiles, sets of registers
[loader.md, "Sets of tiles"](loader.md), "Sets of registers": 30 lists at $B9A994 of blocks of 7 bytes (bank, address, VRAM word address with bit 15 = packed, bytes to send), 23 lists at $B9A50E of
register and value. Read by $B9A924 and $B9A4DC (`load_tile_set`, `load_registers`). Plain blocks are tiles of 8 x 8, 4 bits a pixel (32 bytes: rows of bit planes 0 and 1, then of planes 2 and 3), 2 bits for layer 3
(16 bytes), or pieces of a tile map (words). Reader: `tools/data_tiles.py` (`tile_set`, `register_set`, `vram_of` = VRAM after a row of sets). Checked: `levels`.
No level's routine loads sets 0, 3 and 17 (6 only after a bonus room). Set 17 names the title's tiles ($EF0700) with twice the bytes that the title's own code sends: probably left over.

## 3. Palettes
A colour is a word of 15 bits, red in the low 5. Palettes of layers lie in bank $B9 from $B99A14 on, in pieces of 8 bytes (4 colours); nothing but the code names them: `LoadPalettes` $B999F1 gets A = address,
X = pieces, Y = first colour, and sends them by one DMA. `tools/data_tiles.py` lists every call with its numbers (45 in the listing, one of them with a computed address; and those of the levels' loading routines, which hand the address on
from further away). Pieces overlap: a screen may load 64 pieces where the next palette begins 32 pieces later. The 13 pictures of the map take theirs from the words at $80E1A4.
**Sprites**: 15 colours (30 bytes; colour 0 of a sprite is clear) at an address in bank $BC that the object's script names, $BC81CC-$BC9051; `sprite_palette` in `tools/data_sprites.py` counts them from $BC81CC in steps
of 30. Loaded by $BDF214 ([objects.md](objects.md), "What an object holds"). Colour maths by level: [loader.md](loader.md), $B9D7AE, 230 entries of 4 bytes; the last one's fourth byte is already the first tile behind it.
**Six rooms in negative** (19, 20, 193-196, routine $B987B7) get their colours without `LoadPalettes`: a loop writes the 256 bytes at $B9A01C with every bit turned over, then colour 0 = $4210 and colour $11 = $FFFF
byte by byte; the same routine fills VRAM $5800 with $400 words $1001 and $7000 with 22 words $00FF. `follow` in `tools/data_levels.py` reads such loops out of the listing (`fill`, `inverted colours`, `colour byte`).
A colour in the picture chip has 15 bits: bit 15 of a word in the ROM (set in level 98's palette, for one) is not kept.
Checked: `levels` (every byte of colour that a level's loading routine sends) and `transfers` (source and bytes of every palette a play loaded, sprites' colours included).

## 4. Maps of the levels
[ground.md, "The map of blocks"](ground.md): six tables of 14 rows at $818B94 (map, blocks, VRAM, shapes, how many shapes, ground routine). What has to be added for a reader:
- **A map's length is not stored.** It ends where its blocks begin (same bank), or, for the water (map 5), where its shapes begin. Maps in columns: 16 words a column, from the top; in rows (maps 5 and 8): 64 words a row.
  A second layer's map lies $4B00 bytes (300 columns) behind the first, inside the same stretch.
- **Blocks**: 32 bytes each = 16 words, row by row (word = block * 32 + row * 8 + column * 2), each word as the picture chip takes it (10 bits tile, 3 bits palette, priority, 2 flips). Bits 14 and 15 of the map's
  word turn the block: the order of columns or rows is reversed and the same bits are flipped in each tile word. Their number is not stored either: the highest block a map names + 1 (586, 436, 254, 348, 213, 571,
  291, 386, 393, 230, 128, 389, 124, 122); for five maps the shapes begin exactly there.
- **Shapes**: 2 bytes for each of the first n blocks (table $818C2E), one for each half; forms and flags: ground.md.
- **Where the picture chip has the map** is the map's own word (table $818BE8), written two screens side by side (64 x 32 tiles; maps in rows: 64 x 64). The layer that shows it is the one whose register in
  the level's set of registers names that place: not always layer 1. A column or row that the camera has just reached lies in `ColumnBuffer` / `RowBuffer` until the vblank.
- **The second map** (rooms of level $2E: 46, 56, 204) is always shown from VRAM $7800 and overwrites the plain block that set 10 of tiles puts there.
- **Rooms 92 and 94** (the ship, routine $B98FBB): no layer shows the map's place. The map (16 x 16 blocks) is only the source of the far layer, which is drawn once (loader.md, "Looks"); what stays at
  the map's place are two screens of 32 x 32, each one quarter of the map.
Sizes: `tools/data_maps.py`. Read by $818705-$818F0D (c/ground_map.c), the ground by $818000 (c/ground.c). Reader: `tools/data_maps.py` (`Map.word`, `Map.tiles`, `Map.shape`). Checked: `levels` (the tile map
on the screen in all 229 rooms at two moments, the second map, the far layer's leftovers).

## 5. What belongs to a level (1-229)
Tables by level number ($3E), 230 entries each unless said: [loader.md, "Tables by level in $BC"](loader.md), [levels.md](levels.md).

| table | entry | what | read by |
|---|---|---|---|
| $B9801E, $B981EA, $B983B6 | word | routines: load the pictures, set the effects, play the song | $B98000, $B98010, $B98017 |
| $81D102 | word | flags | $8082B3 (levels.md) |
| $BCBF20 | 2 words | x, y of the start | $B88425 |
| $BCBACA | byte (256) | level a room belongs to | `level_of_room` |
| $BC8000 | word | camera zones: 8 bytes each (x from, lowest y, highest y, flag), $FFFF ends; two words before the list | $BCB079 |
| $BD8000 | word | list of objects | $BDF8C4 |
| $B8B549 | byte | number of its list of bananas | $B8B6AC |
| $B9D7AE | 4 bytes | colour maths | $B9AD17 |
| $80C56C | 2 words | routines of the frame: logic, vblank | $809723 ([levelrun.md](levelrun.md)) |
| $BFFDC8 | word | routine of the set-up | $8086D5 |

**Which pictures a level loads is code, not data**: its routine of $B9801E calls `LoadRegisters` (A = set), `ChooseLevelMap` (A = map 0-13), `LoadTileSet` (A = set), `LoadCommonTiles`, `LoadPalettes` with numbers
loaded just before each call; 31 routines share a few beginnings (loader.md, "Looks"). `follow` in `tools/data_levels.py` reads these numbers out of the listing: it goes through the instructions, into the
routines of bank $B9 and back, and takes no conditional branch. For all 229 levels that gives registers, map, tile sets and palettes, and `check_assets.py levels` compares the result with VRAM and the colours.
Common tiles ($B9906B): set $15, or for a room with flag $0400 set $19 ($16-$18 for the three rooms in the list $B990C6); then sets 4 and $14; set 6 besides when the level is entered again after a bonus room.

**Objects**: [objects.md, "The level's list"](objects.md): entries of 8 bytes (kind, x, y, a word), kind 0 ends; 117 different lists. A group (kind 5) names a list of its own in the same bank, kind 9 a table of
passages between floors (8 bytes each, kind 0 ends). y counts upwards from the level's lower edge ($0200 or $7000).
**Bananas**: [ground.md, "Bananas"](ground.md): entries of 4 bytes, a word 0 ends; a pattern is columns, rows and one bit a banana.
**Camera zones of the levels that go up and down**: ground.md, "Camera zones": $B8ACAE (196 zones) and $B8B481 (20); each table begins with a word for each zone and one for the end.
Reader: `tools/data_levels.py` (`Level`: flags, start, calls, `vram`, `cgram`, `objects`, `bananas`, `zones`; `--picture n` draws the map with the level's tiles and colours and marks the objects).

## 6. Sprites
[loader.md, "Sprites"](loader.md): table $BBCC9C, 2749 entries of 4 bytes (address, bank, a number added to the layer); 2733 different pictures, 1,760,986 bytes: the largest kind of data. To add:
- After the head (5 bytes for the first 35 pictures, 8 for all others) come x, y for each sprite (2 bytes; large ones first, then the two lots of small ones), then the tiles, 32 bytes each: first the
  `tiles to load` of byte 5, which go to the object's first tile and on, then the `low 4 bits of byte 7` more, which go to tile `byte 6` counted from the object's first one.
- A large sprite (16 x 16) uses tiles n, n + 1, n + 16, n + 17; n goes 0, 2, .. 14, 32, 34, ... A small one of the first lot has tile `byte 2` + its number, of the second lot `byte 4` + its number.
- The sprite's corner is at (x, y) of a field whose point (128, 128) is about the object's place; the first sprite is in front.
- Six bytes stand before some pictures of the fire ([ground.md](ground.md), "Effects"): they are no part of the format.
**Boxes**: loader.md, "Boxes": a word for each picture at $BB8000 (address in bank $BB), boxes of 4 words (x, y of the corner, width, height) from $BB9800 on; some begin inside of another. 20 more at $BBA428.
Read by $BBA849 and $BBA772 (c/loader_sprite.c), $BBA4D5 (c/loader_box.c). Reader: `tools/data_sprites.py` (`Picture`: `sprites`, `tile_data`, `pixels`; `box`; `--sheet` draws many).
**Tiles that a script names**: command $94 of a script that makes objects (bank $B5; $B5833B) has type, address, bank and a number of tiles: plain tiles without a head, queued once for the new object
(6 such blocks, 3136 bytes; `script_tiles` in `tools/data_scripts.py`).
Checked: `levels` (the tiles of every object's picture in VRAM, or its entry in the queue for the vblank) and `transfers` (every transfer of the queue $170F in all plays is the tiles of one picture, first or
second part, or a script's block: source and bytes).

## 7. Scripts and lists
[dispatch.md](dispatch.md) has the formats: animations (bank $BE: 440 words at $BE8572, steps of 3 bytes "time, picture" and commands $80-$91), scripts that make objects (bank $B5 from $B5856D: field and value,
or a command $80-$97), sequences of the screens ($BCC3B8: 39 words, records of 8 bytes), the parade ($81D9FA: 67 records of 18 bytes, and its scripts), two rows of lists in bank $B6.
`tools/find_entries.py` (area dispatch) walks all of them; `tools/data_scripts.py` runs those walkers, takes over what they mark and prints single scripts (`--animation n`, `--object address`).
The last record of a sequence that ends with a time of $FFFE or $FFFF has 6 bytes, not 8: the walker marks two bytes of the routine behind it (11 places; `# overlap` in cfg/assets.txt).

## 8. Sound
[sound.md](sound.md), "Tables", "Formats" and "Commands of songs and effects": the sound CPU's loader ($8AA342, $28 bytes) and driver ($8AA372, $D7B bytes), 27 songs (3 bytes each at $8AB15E -> a block with a
head: bytes, address in the sound memory), the effects ($C92D95, a block), 70 samples (3 bytes each at $89FF00 -> loop, bytes, then blocks of 9 bytes as the sound chip takes them), the lists of samples of each
song ($8AB212). Readers: `tools/spcsong.py` (songs and effects, command by command), `tools/spcdis.py` (the program), `tools/data_sound.py` (where each block lies; `--wav n` unpacks a sample).
**A wrong length in the ROM**: the head of song $19 ($D3E2B3) gives $0A23 bytes, the length of song $09, which stands before it. The song itself has at most 766 bytes with its head (pictures of sprites begin at $D3E5B1); the upload sends 1833
bytes more: 472 bytes of those pictures, all 568 of song $1A, and 793 behind it. They lie in sound memory behind the song and are never played.
The directory at $3200 of the sound memory has the samples in the order they were asked for: the 29 common ones, then the song's list. The first logos load list 27 (4 samples) alone, before the common
ones. A screen may load the samples of one song number and play the song of another. While the sound chip is stopped (FLG bit 7) the loader is at work and memory is between two songs.
Checked: `check_assets.py sound`: while a song plays, its block and the effects lie where their heads say and every sample where the directory says, in a room of each song that a level names and in the
recordings of the screens for the others.

## 9. Pictures of the screens
Logos, title, choice of game, the 13 pictures of the map, Cranky, Funky, Candy, game over, the ending: **none is packed**. Each is tiles (4 bits a pixel; the logo's and the title's in the modes of those screens),
a tile map of 32 x 28 words ($700 bytes), and palettes of bank $B9. The code of bank $80 sends each piece with `CopyToVramFar` $B999AD (A = address, X = bank, Y = bytes) after writing the VRAM address to $2116;
the numbers stand in the code before each call. The maps' pieces come from three tables by picture of the map (`$02`, 0-12): $80E13C tiles (4 bytes: address, bank, 0; $7000 bytes are sent, the picture has as
many tiles as its tile map names), $80E170 tile map, $80E1A4 palette (a word, bank $B9; 64 pieces).
Reader: `tools/data_screens.py` (`copies` = every call with source, bytes and VRAM address as far as the code names them: 51 of 58; `map_picture`, `--map n` draws one). Who reads: docs/screens.md, docs/frames.md.
Not followed by `copies`: the seven calls whose source is computed. They are covered otherwise: the maps' calls by the tables above; $8092B2, $809372 and $80E6B7 (`TURNS`) and the tables $808BFC and
$808C0C (`TURN_TABLES`) are tiles that take turns: every few frames the next of 4 or 8 pictures goes to the same place.
Besides the copy routine: $808AF0 sends the tile map of the falling snow or rain ($DF0680, $400 bytes, to VRAM $6000) by a DMA of its own (`DIRECT`); $80F8B0 sends five rows of a game's box in the choice of
game again, a part of the piece $F1C2C7 (`AGAIN`); the makers' logo is written by a loop ($80BAE4: from $EE964B, tiles of mode 7, 64 bytes each, one byte a pixel, to the high bytes of VRAM from 0; the loop writes $3400 bytes, of which the first
$1DC0 are the logo's 119 tiles and the rest pictures of sprites that lie behind them), as is the
tile map of the choice of players ($80DFAA: $FA0700, $300 words, each with $1C00 added) (`BY_LOOP`). The map sends one byte of its tile map first ($80E470), then all of it.
**Letters**: $E9D6DC, 96 letters of 8 x 8 with 2 bits a pixel (16 bytes each). The houses send them as they are ($80EE1B); the map ($80E59C, VRAM $0800) and the parade and false credits ($81D323, VRAM
$1A00, rooms 92 and 94) write each with 16 bytes 0 behind it: tiles of 4 bits (`letters_spread`). Four more letters ($E9DCDC), a second set ($E9DD2D) and a third with accented letters ($CC0000, 100 letters) are never loaded.
What a map's picture sends behind the tiles its tile map names (up to $7000 bytes) reaches VRAM and is never shown; the account calls it "sent with a picture, not shown".
Checked: `transfers` (each of these with source, bytes and VRAM address in all plays of the screens), `levels` (the letters in rooms 92 and 94).
Oddity: Candy's screen ($80EFC8) sends 28,384 bytes from $C01A41, which is 2337 bytes more than bank $C0's lower half has left: the DMA goes on into the program's first routines at $808000.

## 10. Texts
A letter is a byte of ASCII, **bit 7 marks the last letter of a line**. Three places:
- **What Cranky, Funky and Candy say**, bank $D2: 12 topics at $D2A5D6, each a word for English and a word for German (index = the language word `$0567`, 0 or 2); each word is the address of a list of
  words, each the address of a text; a list ends where the next one begins. 16 single words at $D2A97E-$D2A99D name texts directly. A text is up to three lines; a byte 0 where a line would begin ends it.
  355 texts, 905 lines, $D2A99E-$D2FE0F. Read by $80E8E6 (`draw_text`, c/screens_draw.c) and c/frames_houses.c.
- **Names of the places on the map**, bank $B8: $B8A19C has a byte for each level and place (256), the number of its name; $B8A29C a word for English and one for German: the address of 50 words, the
  addresses of the names. One line each. Read by $B8A02A (c/ground_names.c). French (language 4) has no table: [ground.md](ground.md).
- **Credits** $81F08F-$81F404 and the false credits of the last fight $81EFFC-$81F08E: lines one after the other; a byte 0 between two is an empty line. Read by $81EEEE (c/ground_cast.c); first and last
  address are numbers in the code ($81D5B6, $81EECF), the language is not asked.
- **Names of the parade** $81DFD4-$81E1BB: lines one after the other, named by words before them ($81DEB0 on; ground.md, "the parade").
- **Nobody reads**: $81F405-$81FE92 behind the credits: the last lines of an older copy, then the credits in French and in German (313 lines); $D2AD7A-$D2AF65: ten greetings of Cranky that no list names.
Reader: `tools/data_texts.py` (`--write`: all texts into build/assets/texts/). Checked: `texts`: every text that a play showed was read from its first byte on without a hole; the nine instructions that fetch letters
(`LETTER_READERS`) read nothing in the whole ROM but bytes the reader calls text, and no instruction reads both letters and lists. A text that the reader ended too early or looked for in the wrong place
fails that. `$B8A067` reads each letter of a name as a word, so the byte behind a name is read along; behind the last name it is the first byte of the routine at $B8A909.
The scroller of the credits reads two bytes behind the last line ($81EFD5, $81EFDD).

## 11. Code, tables of routines, the header
Instructions: `build/disasm.json` (`make disasm`), with the mark "inferred" for those never seen running. Tables of routines: `cfg/jump_tables.txt`, reasons in dispatch.md. $00FFB0-$00FFFF: the console's header
and vectors ([ROM.md](ROM.md)).
