# Levels and rooms 1-229
$3E = number of the level or room. The tables by level have 230 entries; 0 is used for "none" ($8082B3 makes $16 of it), 230 and up run into data.
Here: 110 start, 73 bonus room, 33 level, 7 boss, 4 room, 1 practice, 1 end. Against Mesen2 (`room:n`, seed 1, about 600 logic frames in each, all memory, beam, one picture inside): 229 identical.
Played from start to goal by buttons alone (2026-12-25): 31 of the 33 levels (not 48 and 109), the bosses 224-229 and the last fight (104), each identical with Mesen2: docs/play.md.

| column | from |
|---|---|
| what | the flags: level = $0001; bonus room = $0020; room = $0400 or $0800 without a parent; start = another place to begin its parent level (109 of 110 have the parent's first loader, and their positions lie in the parent's level). Bosses, practice and end by what was seen |
| scenery | our words, from pictures; levels with the same pair of loaders ($B9801E, $B981EA) share it |
| parent | $BCBACA + n, one byte: the level to which a start belongs. $7EF9FC + (level) holds which start the map loads. Empty: itself. Which level leads to a bonus room is not in this table |
| at | $BCBF20 + 4n: x and y where the Kong begins, y upwards |
| flags | $81D102 + 2n, kept in $1E15 |
| frames | logic frames of the comparison that were spent in this very room. Fewer than 600: the Kong left it or died |

How far that goes: 104575 logic frames inside the 229, at least 126 in each; in 161 the Kong left or died before 600 frames, in 34 before 200 (bonus rooms often end at the first level's start, probably since no way back was noted when the room was entered directly). One seed, about the first ten seconds of each: not the whole level.

Flags as far as understood: $0001 a level of its own on the map; $0002 all others; $0020 bonus room ($B884B6 returns through $0565); $0040 a Kong or animal that was brought along is made again ($80839D, from $055D); $0004 with $0100 special set-up at $80845B;
$0400 see above; $0800 the way in is treated like that of a bonus room ($B884B6). Open: $0008, $0010, $0200.

| n | hex | what | scenery | note | parent | at | flags | against Mesen2 | frames | pictures |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | $01 | level | cave, brown |  |  | 0138,0130 | $0009 | identical | 646 | 3/3 |
| 2 | $02 | bonus room | cave, violet |  |  | 6938,0150 | $0032 | identical | 646 | 3/3 |
| 3 | $03 | bonus room | cave, violet |  |  | 6C38,0150 | $0022 | identical | 167 | 3/3 |
| 4 | $04 | bonus room | cave, violet |  |  | 6D38,00B0 | $0032 | identical | 562 | 3/3 |
| 5 | $05 | bonus room | cave, violet |  |  | 6C38,0150 | $0022 | identical | 426 | 3/3 |
| 6 | $06 | bonus room | cave, violet |  |  | 6940,0050 | $0062 | identical | 646 | 3/3 |
| 7 | $07 | level | cave, dim red |  |  | 1B38,00F0 | $0059 | identical | 646 | 3/3 |
| 8 | $08 | start | jungle, day |  | $16 | 1025,00F4 | $0042 | identical | 646 | 3/3 |
| 9 | $09 | start | cave, brown |  | $01 | 0600,00B4 | $000A | identical | 646 | 3/3 |
| 10 | $0A | level | mine with lamps |  |  | 033C,004F | $0051 | identical | 548 | 3/3 |
| 11 | $0B | start | cave, brown |  | $01 | 1264,0090 | $000A | identical | 295 | 3/3 |
| 12 | $0C | level | jungle at night, rain |  |  | 1770,005A | $0011 | identical | 504 | 3/3 |
| 13 | $0D | level | tree tops and ropes |  |  | 3840,0140 | $0041 | identical | 532 | 3/3 |
| 14 | $0E | start | jungle, day |  | $16 | 0018,0168 | $0042 | identical | 600 | 3/3 |
| 15 | $0F | start | jungle at night, rain |  | $0C | 24C0,018D | $0012 | identical | 542 | 3/3 |
| 16 | $10 | start | cave, dim red |  | $07 | 2E78,01FF | $005A | identical | 646 | 3/3 |
| 17 | $11 | bonus room | cave, violet |  |  | 4000,0020 | $0232 | identical | 139 | 3/3 |
| 18 | $12 | level | cave, dark |  |  | 40B8,012F | $0049 | identical | 545 | 3/3 |
| 19 | $13 | start | cave, dark, with fires |  | $14 | 7A40,00B0 | $0156 | identical | 646 | 3/3 |
| 20 | $14 | level | cave, dark, with fires |  |  | 7148,00CF | $0015 | identical | 516 | 3/3 |
| 21 | $15 | start | cave, dim red |  | $07 | 2928,011E | $005A | identical | 646 | 3/3 |
| 22 | $16 | level | jungle, day |  |  | 0018,0168 | $0041 | identical | 601 | 3/3 |
| 23 | $17 | level | jungle, day |  |  | 63C0,0044 | $0001 | identical | 518 | 3/3 |
| 24 | $18 | level | cave, green |  |  | 8640,00AF | $0009 | identical | 646 | 3/3 |
| 25 | $19 | start | jungle, day |  | $17 | 7750,016F | $0002 | identical | 525 | 3/3 |
| 26 | $1A | bonus room | jungle, day |  |  | 5D90,002F | $0022 | identical | 526 | 3/3 |
| 27 | $1B | bonus room | jungle at night, rain |  |  | 5D88,013F | $0022 | identical | 646 | 3/3 |
| 28 | $1C | bonus room | jungle at night, rain |  |  | 5F9E,004F | $0232 | identical | 138 | 3/3 |
| 29 | $1D | start | jungle room, sunset |  | $0D | 47C8,0148 | $0052 | identical | 548 | 3/3 |
| 30 | $1E | bonus room | jungle room, sunset |  |  | 6090,012F | $0032 | identical | 168 | 3/3 |
| 31 | $1F | bonus room | jungle room, sunset |  |  | 6190,012F | $0032 | identical | 168 | 3/3 |
| 32 | $20 | bonus room | jungle room, sunset |  |  | 5E00,002F | $0032 | identical | 646 | 3/3 |
| 33 | $21 | bonus room | jungle, day |  |  | 5D88,0030 | $0022 | identical | 646 | 3/3 |
| 34 | $22 | level | under water, green |  |  | 0170,6460 | $0041 | identical | 527 | 3/3 |
| 35 | $23 | start | cave, green |  | $18 | 99E5,01A8 | $000A | identical | 541 | 3/3 |
| 36 | $24 | level | snow |  |  | 0248,0047 | $0001 | identical | 646 | 3/3 |
| 37 | $25 | start | jungle, day |  | $16 | 080C,00D8 | $0042 | identical | 646 | 3/3 |
| 38 | $26 | start | cave, brown |  | $01 | 0F37,0186 | $004A | identical | 526 | 3/3 |
| 39 | $27 | level | mine walkways |  |  | 001D,015A | $0001 | identical | 540 | 3/3 |
| 40 | $28 | start | snow |  | $24 | 1D68,00E8 | $0002 | identical | 646 | 3/3 |
| 41 | $29 | start | cave, dark |  | $12 | 5005,01B8 | $004A | identical | 536 | 3/3 |
| 42 | $2A | start | under water, green |  | $22 | 037C,69E0 | $0042 | identical | 547 | 3/3 |
| 43 | $2B | level | mine walkways |  |  | 3B28,0094 | $0001 | identical | 534 | 3/3 |
| 44 | $2C | start | mine walkways |  | $2B | 5350,0110 | $0002 | identical | 497 | 3/3 |
| 45 | $2D | start | mine with lamps |  | $0A | 1920,015A | $0052 | identical | 541 | 3/3 |
| 46 | $2E | level | mine cart |  |  | 0040,00F0 | $0001 | identical | 646 | 3/3 |
| 47 | $2F | level | mine walkways |  |  | 6BA8,00CF | $0001 | identical | 535 | 3/3 |
| 48 | $30 | level | mine walkways |  |  | 99A8,0094 | $0001 | identical | 541 | 3/3 |
| 49 | $31 | level | mine, green fog |  |  | 34C8,0050 | $0011 | identical | 551 | 3/3 |
| 50 | $32 | bonus room | mine with lamps |  |  | 5B60,0130 | $0032 | identical | 526 | 3/3 |
| 51 | $33 | bonus room | mine with lamps |  |  | 5B60,0050 | $0232 | identical | 178 | 3/3 |
| 52 | $34 | practice | cave, violet |  |  | AF40,0030 | $0001 | identical | 332 | 3/3 |
| 53 | $35 | start | temple, outside |  | $42 | 3040,01FF | $0842 | identical | 393 | 3/3 |
| 54 | $36 | level | mine, dark, lamps switched by barrels |  |  | 6248,004F | $0011 | identical | 445 | 3/3 |
| 55 | $37 | bonus room | mine, dark, lamps switched by barrels |  |  | 9148,0030 | $0232 | identical | 192 | 3/3 |
| 56 | $38 | start | mine cart |  | $2E | 1D32,0092 | $0002 | identical | 564 | 3/3 |
| 57 | $39 | start | mine walkways |  | $2F | 805A,013A | $0002 | identical | 531 | 3/3 |
| 58 | $3A | start | mine walkways |  | $30 | ABD2,0120 | $0002 | identical | 503 | 3/3 |
| 59 | $3B | start | mine walkways | with a mine cart | $27 | 1A44,0118 | $0002 | identical | 517 | 3/3 |
| 60 | $3C | start | mine, green fog |  | $31 | 4860,0170 | $0012 | identical | 616 | 3/3 |
| 61 | $3D | start | mine, dark, lamps switched by barrels |  | $36 | 7640,010A | $0012 | identical | 547 | 3/3 |
| 62 | $3E | level | under water, blue coral |  |  | 0028,535F | $0041 | identical | 646 | 3/3 |
| 63 | $3F | start | under water, blue coral |  | $3E | 0192,5B10 | $0042 | identical | 646 | 3/3 |
| 64 | $40 | level | factory |  |  | 0238,011F | $0041 | identical | 592 | 3/3 |
| 65 | $41 | level | factory, the light goes out |  |  | 2FA0,015F | $0001 | identical | 646 | 3/3 |
| 66 | $42 | level | temple, outside |  |  | 08A0,0030 | $0041 | identical | 646 | 3/3 |
| 67 | $43 | level | temple, outside |  |  | 3480,002F | $0041 | identical | 506 | 3/3 |
| 68 | $44 | start | factory |  | $40 | 15A0,012A | $0042 | identical | 646 | 3/3 |
| 69 | $45 | start | factory, the light goes out |  | $41 | 40A0,0130 | $0002 | identical | 446 | 3/3 |
| 70 | $46 | bonus room | cave, violet |  |  | AF40,0150 | $0222 | identical | 138 | 3/3 |
| 71 | $47 | bonus room | cave, violet | the hoard, empty |  | B0C0,002F | $0022 | identical | 397 | 3/3 |
| 72 | $48 | bonus room | cave, violet |  |  | B340,0050 | $0222 | identical | 369 | 3/3 |
| 73 | $49 | bonus room | mine, dark, lamps switched by barrels |  |  | 5E40,0150 | $0232 | identical | 138 | 3/3 |
| 74 | $4A | bonus room | mine with lamps |  |  | 0080,0020 | $0222 | identical | 209 | 3/3 |
| 75 | $4B | bonus room | mine with lamps |  |  | 0140,0050 | $0222 | identical | 175 | 3/3 |
| 76 | $4C | bonus room | cave, violet | the hoard, full of bananas; shown at the end, before $5E |  | B0C0,002F | $0022 | identical | 371 | 3/3 |
| 77 | $4D | bonus room | cave, violet |  |  | AF40,0150 | $0222 | identical | 138 | 3/3 |
| 78 | $4E | bonus room | mine walkways |  |  | C9A0,002F | $0022 | identical | 526 | 3/3 |
| 79 | $4F | bonus room | mine walkways |  |  | C9A0,002F | $0062 | identical | 170 | 3/3 |
| 80 | $50 | bonus room | mine walkways |  |  | C9A0,002F | $0222 | identical | 646 | 3/3 |
| 81 | $51 | start | mine walkways |  | $D9 | D882,01FF | $0042 | identical | 222 | 3/3 |
| 82 | $52 | bonus room | temple, outside |  |  | 0058,014F | $0222 | identical | 205 | 3/3 |
| 83 | $53 | bonus room | temple, outside |  |  | 0048,002F | $0022 | identical | 146 | 3/3 |
| 84 | $54 | start | huts in high trees |  | $A4 | 26CE,01FF | $0802 | identical | 216 | 3/3 |
| 85 | $55 | bonus room | temple, outside |  |  | 6680,0020 | $0222 | identical | 209 | 3/3 |
| 86 | $56 | bonus room | temple, outside |  |  | 0048,002F | $0022 | identical | 462 | 3/3 |
| 87 | $57 | bonus room | temple, outside |  |  | 0048,002F | $0022 | identical | 646 | 3/3 |
| 88 | $58 | start | temple, outside |  | $42 | 1B60,00F0 | $0042 | identical | 476 | 3/3 |
| 89 | $59 | start | temple, outside |  | $43 | 4980,0100 | $0042 | identical | 646 | 3/3 |
| 90 | $5A | bonus room | jungle room, sunset |  |  | 5F90,004F | $0232 | identical | 171 | 3/3 |
| 91 | $5B | bonus room | jungle room, sunset |  |  | 5F90,012F | $0032 | identical | 168 | 3/3 |
| 92 | $5C | bonus room | inside the tree house |  |  | 00E0,0127 | $0022 | identical | 126 | 3/3 |
| 93 | $5D | bonus room | jungle, day |  |  | 8FE0,0020 | $0222 | identical | 209 | 3/3 |
| 94 | $5E | end | inside the tree house | the parade of the cast |  | 00E0,012F | $0022 | identical | 646 | 3/3 |
| 95 | $5F | start | jungle, day |  | $16 | 0088,00AF | $0042 | identical | 425 | 3/3 |
| 96 | $60 | bonus room | factory |  |  | 5938,015F | $0222 | identical | 151 | 3/3 |
| 97 | $61 | bonus room | factory |  |  | 5938,003F | $0022 | identical | 646 | 3/3 |
| 98 | $62 | start | ice cave |  | $6D | 0420,6B38 | $0A02 | identical | 646 | 3/3 |
| 99 | $63 | bonus room | factory |  |  | 5D80,0020 | $0222 | identical | 131 | 3/3 |
| 100 | $64 | bonus room | factory |  |  | 5E38,005F | $0222 | identical | 192 | 3/3 |
| 101 | $65 | start | pine forest |  | $A5 | 27A0,01FF | $0802 | identical | 248 | 3/3 |
| 102 | $66 | bonus room | snow |  |  | 3A08,0167 | $0222 | identical | 313 | 3/3 |
| 103 | $67 | bonus room | snow |  |  | 3A30,0027 | $0022 | identical | 646 | 3/3 |
| 104 | $68 | boss | deck of the ship | the last fight, on the ship |  | 0000,0128 | $0002 | identical | 646 | 3/3 |
| 105 | $69 | bonus room | snow |  |  | 3980,0020 | $0222 | identical | 131 | 3/3 |
| 106 | $6A | bonus room | snow |  |  | 4020,0047 | $0222 | identical | 209 | 3/3 |
| 107 | $6B | bonus room | snow |  |  | 3A30,0027 | $0022 | identical | 646 | 3/3 |
| 108 | $6C | room | jungle, day |  |  | 9628,0150 | $0402 | identical | 646 | 3/3 |
| 109 | $6D | level | ice cave |  |  | 0040,63EF | $0201 | identical | 550 | 3/3 |
| 110 | $6E | start | jungle, day |  | $16 | 10E4,01FF | $0042 | identical | 411 | 3/3 |
| 111 | $6F | start | jungle at night, rain |  | $0C | 2938,00E8 | $0012 | identical | 641 | 3/3 |
| 112 | $70 | start | jungle at night, rain |  | $0C | 3464,01FF | $0012 | identical | 331 | 3/3 |
| 113 | $71 | start | jungle room, sunset |  | $0D | 5780,01FF | $0052 | identical | 646 | 3/3 |
| 114 | $72 | start | jungle room, sunset |  | $0D | 5004,01FF | $0052 | identical | 646 | 3/3 |
| 115 | $73 | start | jungle room, sunset |  | $0D | 5888,01FF | $0052 | identical | 646 | 3/3 |
| 116 | $74 | start | jungle room, sunset |  | $0D | 5910,01FF | $0052 | identical | 646 | 3/3 |
| 117 | $75 | start | jungle room, sunset |  | $0D | 5C88,00F8 | $0052 | identical | 187 | 3/3 |
| 118 | $76 | start | jungle, day |  | $17 | 7720,0138 | $0002 | identical | 646 | 3/3 |
| 119 | $77 | start | jungle, day |  | $17 | 7A80,00D8 | $0002 | identical | 549 | 3/3 |
| 120 | $78 | start | cave, dim red |  | $07 | 2540,00D4 | $005A | identical | 368 | 3/3 |
| 121 | $79 | start | cave, dim red |  | $07 | 3ED0,01FF | $005A | identical | 186 | 3/3 |
| 122 | $7A | start | cave, dark |  | $12 | 5554,01FF | $004A | identical | 391 | 3/3 |
| 123 | $7B | start | cave, dark |  | $12 | 6528,00EF | $004A | identical | 353 | 3/3 |
| 124 | $7C | start | cave, dark |  | $12 | 67C0,0088 | $004A | identical | 402 | 3/3 |
| 125 | $7D | start | cave, green |  | $18 | 86B0,01FF | $000A | identical | 386 | 3/3 |
| 126 | $7E | start | cave, green |  | $18 | 9928,01FF | $000A | identical | 646 | 3/3 |
| 127 | $7F | start | cave, green |  | $18 | AE24,01FF | $000A | identical | 200 | 3/3 |
| 128 | $80 | start | mine with lamps |  | $0A | 21D0,01FF | $0052 | identical | 425 | 3/3 |
| 129 | $81 | start | mine with lamps |  | $0A | 2788,01FF | $0052 | identical | 397 | 3/3 |
| 130 | $82 | start | mine, green fog |  | $31 | 4AF0,01FF | $0012 | identical | 646 | 3/3 |
| 131 | $83 | start | mine, green fog |  | $31 | 4D10,01FF | $0012 | identical | 504 | 3/3 |
| 132 | $84 | start | mine, dark, lamps switched by barrels |  | $36 | 6510,01FF | $0012 | identical | 369 | 3/3 |
| 133 | $85 | start | mine, dark, lamps switched by barrels |  | $36 | 8031,0078 | $0012 | identical | 248 | 3/3 |
| 134 | $86 | start | mine walkways |  | $2B | 3DA0,01FF | $0002 | identical | 436 | 3/3 |
| 135 | $87 | start | mine walkways |  | $2B | 6AC8,01FF | $0002 | identical | 185 | 3/3 |
| 136 | $88 | start | mine walkways |  | $2F | 7F60,01FF | $0002 | identical | 310 | 3/3 |
| 137 | $89 | start | mine walkways |  | $2F | 98C0,01FF | $0002 | identical | 188 | 3/3 |
| 138 | $8A | start | mine walkways |  | $2F | 8060,01FF | $0002 | identical | 330 | 3/3 |
| 139 | $8B | start | mine walkways |  | $30 | 9C50,01FF | $0002 | identical | 223 | 3/3 |
| 140 | $8C | start | mine walkways |  | $27 | 0FC8,01FF | $0002 | identical | 445 | 3/3 |
| 141 | $8D | start | mine walkways |  | $27 | 24E0,01FF | $0002 | identical | 222 | 3/3 |
| 142 | $8E | start | mine walkways |  | $27 | 3870,01FF | $0002 | identical | 430 | 3/3 |
| 143 | $8F | start | factory |  | $40 | 04B0,01FF | $0042 | identical | 611 | 3/3 |
| 144 | $90 | start | factory |  | $40 | 0B50,01FF | $0042 | identical | 539 | 3/3 |
| 145 | $91 | start | factory |  | $40 | 20D0,01FF | $0042 | identical | 258 | 3/3 |
| 146 | $92 | start | factory, the light goes out |  | $41 | 51B0,01FF | $0002 | identical | 614 | 3/3 |
| 147 | $93 | start | factory, the light goes out |  | $41 | 56C0,01FF | $0002 | identical | 433 | 3/3 |
| 148 | $94 | start | snow |  | $24 | 0370,01FF | $0002 | identical | 646 | 3/3 |
| 149 | $95 | start | snow |  | $24 | 1D68,01FF | $0002 | identical | 476 | 3/3 |
| 150 | $96 | start | snow |  | $24 | 2570,01FF | $0002 | identical | 374 | 3/3 |
| 151 | $97 | bonus room | cave, violet |  |  | 6C38,0150 | $0022 | identical | 646 | 3/3 |
| 152 | $98 | bonus room | cave, violet |  |  | 6C38,0150 | $0022 | identical | 646 | 3/3 |
| 153 | $99 | bonus room | cave, violet |  |  | AF40,0030 | $0062 | identical | 131 | 3/3 |
| 154 | $9A | bonus room | cave, violet |  |  | 6C38,0150 | $0022 | identical | 526 | 3/3 |
| 155 | $9B | bonus room | cave, violet |  |  | AF40,0150 | $0222 | identical | 138 | 3/3 |
| 156 | $9C | bonus room | cave, violet |  |  | 4000,0020 | $0222 | identical | 209 | 3/3 |
| 157 | $9D | bonus room | mine walkways |  |  | C9B0,002F | $0022 | identical | 526 | 3/3 |
| 158 | $9E | bonus room | mine walkways |  |  | C9B0,002F | $0022 | identical | 156 | 3/3 |
| 159 | $9F | bonus room | mine walkways |  |  | C9B0,002F | $0022 | identical | 646 | 3/3 |
| 160 | $A0 | bonus room | mine walkways |  |  | C9B0,002F | $0022 | identical | 526 | 3/3 |
| 161 | $A1 | bonus room | mine walkways |  |  | CAB8,0050 | $0222 | identical | 196 | 3/3 |
| 162 | $A2 | bonus room | mine walkways |  |  | CAB8,0050 | $0222 | identical | 175 | 3/3 |
| 163 | $A3 | bonus room | factory |  |  | 5948,003F | $0022 | identical | 646 | 3/3 |
| 164 | $A4 | level | huts in high trees |  |  | 00A4,006B | $0001 | identical | 537 | 3/3 |
| 165 | $A5 | level | pine forest |  |  | 0260,0090 | $0001 | identical | 592 | 3/3 |
| 166 | $A6 | room | under water, blue coral |  |  | 02B0,4FC8 | $0402 | identical | 646 | 3/3 |
| 167 | $A7 | level | snow |  |  | 4400,0047 | $0041 | identical | 642 | 3/3 |
| 168 | $A8 | start | snow |  | $A7 | 56C0,0100 | $0042 | identical | 521 | 3/3 |
| 169 | $A9 | start | huts in high trees |  | $A4 | 1140,0074 | $0002 | identical | 525 | 3/3 |
| 170 | $AA | start | pine forest |  | $A5 | 1560,0138 | $0002 | identical | 452 | 3/3 |
| 171 | $AB | start | ice cave |  | $6D | 0150,66EF | $0202 | identical | 536 | 3/3 |
| 172 | $AC | start | snow |  | $A7 | 4C20,01FF | $0042 | identical | 254 | 3/3 |
| 173 | $AD | start | snow |  | $A7 | 6260,01FF | $0042 | identical | 379 | 3/3 |
| 174 | $AE | start | temple, outside |  | $42 | 0AF0,01FF | $0042 | identical | 646 | 3/3 |
| 175 | $AF | start | temple, outside |  | $42 | 1230,01FF | $0042 | identical | 559 | 3/3 |
| 176 | $B0 | start | temple, outside |  | $42 | 1750,01FF | $0042 | identical | 646 | 3/3 |
| 177 | $B1 | start | temple, outside |  | $43 | 3BB0,01FF | $0042 | identical | 316 | 3/3 |
| 178 | $B2 | start | temple, outside |  | $43 | 5256,01FF | $0042 | identical | 646 | 3/3 |
| 179 | $B3 | bonus room | huts in high trees |  |  | 2980,0020 | $0222 | identical | 209 | 3/3 |
| 180 | $B4 | bonus room | huts in high trees |  |  | 2A40,002B | $0022 | identical | 526 | 3/3 |
| 181 | $B5 | start | huts in high trees |  | $A4 | 0238,01FF | $0002 | identical | 233 | 3/3 |
| 182 | $B6 | start | huts in high trees |  | $A4 | 1A60,01FF | $0002 | identical | 444 | 3/3 |
| 183 | $B7 | bonus room | pine forest |  |  | 2C40,012F | $0022 | identical | 463 | 3/3 |
| 184 | $B8 | bonus room | pine forest |  |  | 2C40,012F | $0022 | identical | 138 | 3/3 |
| 185 | $B9 | bonus room | pine forest |  |  | 2C40,004F | $0222 | identical | 138 | 3/3 |
| 186 | $BA | start | pine forest |  | $A5 | 0AF0,01FF | $0002 | identical | 558 | 3/3 |
| 187 | $BB | start | pine forest |  | $A5 | 12C0,01FF | $0002 | identical | 448 | 3/3 |
| 188 | $BC | start | pine forest |  | $A5 | 27A0,01FF | $0002 | identical | 248 | 3/3 |
| 189 | $BD | start | mine walkways |  | $2F | 9760,01FF | $0802 | identical | 352 | 3/3 |
| 190 | $BE | bonus room | factory |  |  | 5948,003F | $0022 | identical | 462 | 3/3 |
| 191 | $BF | level | under water, brown rocks |  |  | 0018,4628 | $0041 | identical | 515 | 3/3 |
| 192 | $C0 | start | under water, brown rocks |  | $BF | 033C,4982 | $0042 | identical | 592 | 3/3 |
| 193 | $C1 | bonus room | cave, dark, with fires |  |  | 6C38,0150 | $0136 | identical | 526 | 3/3 |
| 194 | $C2 | start | cave, dark, with fires |  | $14 | 7CD0,01FF | $0116 | identical | 364 | 3/3 |
| 195 | $C3 | bonus room | cave, dark, with fires |  |  | 6CC0,014F | $0136 | identical | 453 | 3/3 |
| 196 | $C4 | start | cave, dark, with fires |  | $14 | 8510,01FF | $0116 | identical | 195 | 3/3 |
| 197 | $C5 | bonus room | ice cave |  |  | 0660,6E2F | $0022 | identical | 465 | 3/3 |
| 198 | $C6 | bonus room | ice cave |  |  | 0450,62AF | $0222 | identical | 236 | 3/3 |
| 199 | $C7 | start | ice cave |  | $6D | 0060,65AF | $0202 | identical | 468 | 3/3 |
| 200 | $C8 | start | ice cave |  | $6D | 0620,63AF | $0202 | identical | 548 | 3/3 |
| 201 | $C9 | start | cave, green |  | $01 | 0920,01FF | $000A | identical | 433 | 3/3 |
| 202 | $CA | bonus room | ice cave |  |  | 06D0,6E2F | $0022 | identical | 526 | 3/3 |
| 203 | $CB | start | ice cave |  | $6D | 0568,6950 | $0202 | identical | 646 | 3/3 |
| 204 | $CC | start | mine cart |  | $2E | 44B8,01FF | $0802 | identical | 462 | 3/3 |
| 205 | $CD | start | mine, green fog |  | $31 | 53B0,01FF | $0812 | identical | 646 | 3/3 |
| 206 | $CE | level | huts in high trees, pale |  |  | 2B50,0109 | $0041 | identical | 520 | 3/3 |
| 207 | $CF | start | huts in high trees, pale |  | $CE | 3ABC,0120 | $0042 | identical | 514 | 3/3 |
| 208 | $D0 | level | pine forest |  |  | 3060,008F | $0001 | identical | 524 | 3/3 |
| 209 | $D1 | start | pine forest |  | $D0 | 3F40,0128 | $0002 | identical | 448 | 3/3 |
| 210 | $D2 | room | snow |  |  | 6BE0,0187 | $0402 | identical | 646 | 3/3 |
| 211 | $D3 | room | cave, violet |  |  | BEB0,002F | $0402 | identical | 646 | 3/3 |
| 212 | $D4 | bonus room | pine forest |  |  | 5940,004F | $0022 | identical | 140 | 3/3 |
| 213 | $D5 | bonus room | huts in high trees, pale |  |  | 4E40,0145 | $0222 | identical | 184 | 3/3 |
| 214 | $D6 | start | huts in high trees, pale |  | $CE | 4B48,01FF | $0042 | identical | 257 | 3/3 |
| 215 | $D7 | bonus room | huts in high trees, pale |  |  | 2A40,002B | $0022 | identical | 646 | 3/3 |
| 216 | $D8 | start | huts in high trees, pale |  | $CE | 3070,01FF | $0042 | identical | 294 | 3/3 |
| 217 | $D9 | level | mine walkways |  |  | CCA0,004F | $0041 | identical | 504 | 3/3 |
| 218 | $DA | start | mine walkways |  | $D9 | D420,0128 | $0042 | identical | 548 | 3/3 |
| 219 | $DB | start | pine forest |  | $D0 | 5798,01FF | $0002 | identical | 394 | 3/3 |
| 220 | $DC | bonus room | pine forest |  |  | 2C40,012F | $0022 | identical | 646 | 3/3 |
| 221 | $DD | start | pine forest |  | $D0 | 54F0,01FF | $0002 | identical | 520 | 3/3 |
| 222 | $DE | level | under water, brown rocks |  |  | 0030,3F90 | $0041 | identical | 646 | 3/3 |
| 223 | $DF | start | under water, brown rocks |  | $DE | 0432,427C | $0042 | identical | 538 | 3/3 |
| 224 | $E0 | boss | boss's arena | a beaver |  | 0030,012F | $0002 | identical | 646 | 3/3 |
| 225 | $E1 | boss | boss's arena | a bird |  | 0130,0033 | $0002 | identical | 646 | 3/3 |
| 226 | $E2 | boss | boss's arena | a beaver, purple |  | 0030,012F | $0002 | identical | 646 | 3/3 |
| 227 | $E3 | boss | boss's arena | a drum that drops others |  | 0130,0033 | $0002 | identical | 646 | 3/3 |
| 228 | $E4 | boss | boss's arena | a bird |  | 0130,0033 | $0002 | identical | 646 | 3/3 |
| 229 | $E5 | boss | boss's arena | a bee; has to be hit with barrels |  | 0030,012F | $0002 | identical | 647 | 3/3 |
