# Dispatch: how the game reaches code indirectly
No C of its own. This page lists every way in which the game jumps to an address that is not written in the instruction itself, who sets the pointer, from which table or
script, and why each table ends where it ends. The same knowledge is data for the disassembler: `cfg/jump_tables.txt` (plain tables), `cfg/entries.d/dispatch.txt`
(made by `tools/find_entries.py` from the ROM: scripts, records, lists), `cfg/dispatchers.txt` (empty, see below).

All routines named here run with A and the index registers 16 bits wide. Numbers are hexadecimal unless a unit follows.

## Every indirect jump of the decoded code
17 instructions jump through memory, 122 through one of 118 tables in ROM (`jmp/jsr (table,x)`). There is no other way: no return address is pushed except the two below, no
instruction uses the stack as a base (`n,s`), no routine pulls its own return address, and no call is followed by bytes that are not code
(searched in all decoded code, 2026-12-24). So the form of DKC2, a routine that never returns to its `jsr` and has a table behind the call, **does not occur**:
`cfg/dispatchers.txt` has no entry.

| at | instruction | pointer set by | from | bank of the routine, DB there |
|---|---|---|---|---|
| $80A98B | `jmp ($001C)` | `lda #routine` then `jmp $80C20B`, `jmp $80810E` or `sta $1C` | 17 numbers in the code of bank $80 | $80; DB as the interrupted code left it |
| $8080C5 | `jsr ($0508,x)`, X = 0 | $8081C7 (A = list), $8081CF (next step) | lists of words $8081E1-$8081F2 | $80, DB $80 |
| $8086E0 | `jml [$007A]` | $8086D5: `lda $BFFDC8,x`, $7C = $80 | 230 words, by level | $80 |
| $809729, $80972D | `jsr ($C56C,x)`, `jmp ($C56E,x)` | X = level * 4 | 230 pairs | $80 |
| $80CEFF | `jmp ($007A)` | $80CEEC: `lda $CF02,y`, Y = kind of the actor | 15 words | $80 |
| $81800A | `jmp ($1B0F)` | $818CA8: `lda $8C4A,y` when a level is loaded | 14 words, by kind of level | $81, DB $81 |
| $818448 | `jmp ($009A)` | $81814D: `lda $8184C9,x`; $8182DE, $8182FD: `lda $81844B,x` | 2 tables of 64 by shape of the ground | $81 |
| $B9800D, $B98014, $B9801B | `jmp (table,x)` | X = level * 2 | 3 tables of 230 | $B9 |
| $BE813B | `jml [$007A]` | $1341,x and $130D,x of the object, set by command $84 | animation scripts | any |
| $BE8179 | `jml [$007A]` after `phk`, `pea $810D` | command $81 | animation scripts | any; returns to $BE810E |
| $BE8194 | `jmp ($007A)` | command $83 | animation scripts | $BE, DB $BE |
| $BE8149 | `jmp ($83CD,x)` | the command byte | 18 commands | $BE |
| $81D93E, $81D974, $81D98F, $81D94C | as the four above | the scripts of bank $81 | | returns to $81D911 |
| $B5807D | `jmp ($8080,x)` | the command word | 24 commands | $B5 |
| $B583CD | `jsr ($0002,x)`, X = place in the script | command $95 | scripts that make objects | $B5, DB $B5 |
| $BCF0D9 | `jmp ($007C)` | $BCF057: word 0 of a record | sequences | $BC, DB $BC |
| $BDFE92 | `jsr ($F8D2,x)` | kind of a record | 17 words (kind 0 is the end and never called) | $BD |
| $BDFD4C | `jsr ($0006,x)`, X = the record | a record of kind 8 | lists of the levels | $BD, DB $BD |
| $B687D2, $B697D6 | `jsr ($0000,x)`, X = the record | $1375,x of the object | lists in bank $B6 | $B6, DB $B6 |
| $BF8179, $BF808F | `jmp ($817C,x)`, X = type * 4 | $0D45,x of the object | 121 types, 4 bytes each | $BF |

The other `jmp (table,x)` pick by the state of one kind of object (`$1029,x`, `$1561,x`) or by the animal that is played (`$180F`, ten tables of 19 from $BFC216);
their table stands right behind the `jmp`. All are in `cfg/jump_tables.txt`.

## Tables in ROM
A table ends (a) where the lowest routine it names begins, (b) where the next table begins, or (c) where code that is reached otherwise begins. `tools/find_entries.py --verify`
checks that for each one. Two have another end, written in the tool (`OTHER_ENDS`).

| table | entries | index | ends because |
|---|---|---|---|
| $BFFDC8 | 230 words | level ($3E) | 54 words of another kind follow at $BFFF94 (values a little below these routines; nobody found reads them) |
| $80C56C | 230 * 2 words | level | (c): code at $80C904 |
| $B9801E, $B981EA, $B983B6 | 230 words each | level | (b), (b), (a) $B98582 |
| $BF817C | 121 * (word, flags word) | type of object | (a) $BF8360, a row of `jml` |
| $BF84CA | 87 | state of a Kong | (c) |
| $80CF02 | 15 | kind of actor on the screens | (a) $80CF20. Entry 0 is never used (`beq`) |
| $BE83CD | 18 | command $80-$91 | (c) $BE83F1. The disassembler alone took the next two bytes for an entry and decoded data at $BEAB4B |
| $81D9E6 | 10 | command $80-$89 | the records at $81D9FA follow |
| $B58080 | 24 | command $80-$97 | (a) |
| $818C4A | 14 | kind of level | (c) $818C66. Three different routines: $81800D, $818168, $81831B |
| $81844B | 126 | shape of the ground | (c) $818547. Two tables of 64: the second, $8184C9, begins in the last word of the first, and its entries 0 and 63 do not exist |
| $BFC216 ... $BFC36C | 10 * 19 | animal or Kong ($180F) | (b); the last (c) $BFC392 |
| $BDF8D2 | 17 | kind of a level's record | (a) |
| $BFF84A | 9 | state | numbers follow ($BFF85C,y). The disassembler alone took $FFFD for an address |
| 99 more | 2 to 113 | state | (a) or (c) |

## Animation scripts (bank $BE)
$BE80AF starts animation A for the object in $82: the script's address comes from $BE8572 (440 words; ends where the first script begins, $BE88E2). $BE80E1 runs
it once per frame. Between the scripts stand the routines they call.

| object, by slot | meaning |
|---|---|
| $10D1,x | number of the animation |
| $116D,x | place in the script |
| $1105,x | time left of the picture, 1/256 frame; $1139,x is taken off in every frame ($0100 = normal speed) |
| $0D11,x | picture |
| $1341,x, $130D,x | routine for every frame and its bank; bank 0 = none |

A byte below $80 begins a picture: time, picture number (3 bytes). Commands:

| byte | bytes | what | code address |
|---|---|---|---|
| $80, $91 | 1 | from the start again | |
| $81 | 4 | call a routine now (`rtl`) | 3 bytes, any bank |
| $82 | 3 | go on at another place of the script | |
| $83 | 3 | wait: the routine jumps to $BE811B (stay) or $BE84D7 (go on behind the command) | word, bank $BE |
| $84 | 4 | set the routine for every frame; bank 0 switches it off | 3 bytes |
| $85-$8D | 6, 10, 8, 5, 6, 10, 8, 5, 5 | pictures of two objects together, with places | |
| $8E, $8F, $90 | 2 | sound ($BFFB5E, $BFFB71, $BFFB8F) | |

`$83` with $BE811B itself as the routine means "stay here for ever", so the walker stops there. Found: 196 routines by $81, 20 by $83, 38 by $84.
$BE83F1 and $BE8414 are a second, simpler interpreter (pictures and jumps only, also backwards), called from $BFDF42 and $BFE00C.

## Scripts of bank $81
The same interpreter once more at $81D8F9 (start $81D8CB with A = address of the script), with commands $80/$89 again, $81 call (4 bytes), $82 go to (3), $83 wait (3; stay
= $81D91E), $84-$86 sound (2), $87 set a counter (2), $88 count down and go to (3). Scripts are named by address: word 14 of the 67 records of 18 bytes at $81D9FA
(read by $81D4CE; the row ends with $FFFF) and four `lda #script` in the code. Probably the parade of the cast at the end of the game. 6 routines by $81, none by $83.

## Scripts that make objects (bank $B5)
$B5806E runs the script at Y for the new object in $86. Scripts stand one behind the other from $B5856D to the end of the bank, 1437 of them; a word of zero stands
between some. A word below $8000 is the address of a field (D is set to it, X = slot) and the next word its value; from $8000 on the high byte is a command:

| command | bytes | what |
|---|---|---|
| $80, $83 | 2 | end |
| $81 | 4 | start an animation |
| $82 | 4 | run another script first |
| $84-$87, $89-$8C, $93 | 2 (4 for $86) | bits of $0C69,x (direction, priority) |
| $88, $8D, $8E, $91, $96, $97 | 4 | palette and other values |
| $8F, $90, $92 | 6 | place relative to the object in $82 |
| $94 | 8 | pictures to be loaded |
| $95 | 4 | **call the routine named in the operand**, bank $B5 |

Only 8 routines are called that way ($B58401-$B5854C). The field values also carry addresses of data in the object's own bank (for example $1375 = a list of bank $B6).

## Lists of the levels (bank $BD)
$BD8000: 230 words, the list of each level. Records of 8 bytes: kind 1-16, x, two words; kind 0 ends the list. $BDFE8A calls the routine of the kind while the camera
reaches the record. Kind 8 ($BDFD22) calls word 3 of the record once: 12 small routines at $BDFD53-$BDFDCD that set and clear flags. 12,488 records.

## Sequences (bank $BC)
$BCEFCA, called by the actors of the screens ($80CF20 and others). $BCC3B8: 39 words. Records of 8 bytes: routine, when (0 never, 1 when the record begins, 2 in every frame), time, picture. A time of $FFFE
(from the start) or $FFFF (word 3 = next sequence) ends one; four have no end mark and are stepped from outside, they end where the next sequence begins. 37 routines.

## Frames and steps (bank $80)
The NMI jumps through $1C. While a frame's logic runs, $1C = $80A98E, which only restores the brightness. Values (all found as numbers in the code): $80A9 level,
$A98E, and one for each screen: $BC9E, $CC69, $DA98, $DEAC, $E047, $E677, $EA43, $EE54, $F0F3, $F29C, $F387, $F592, $F848, $FBFB.
The level's frame calls one step; the lists are $81E1, $81E3, $81E7 and $81EF, all inside the 9 words at $8081E1: steps $822C, $8279, $9723, $82D2 and $9ADA (an `rts`).
A step goes on with `jmp $8081CF`. `$808C1C` compares the step with $81FE and $8218: these two routines exist, but no list names them.

## Lists of bank $B6
Two rows of lists that an object walks through with $1375,x: records of 10 bytes at $B68813 (9 lists; all name $B687ED) and of 6 bytes at $B68A4E (17 lists; $B69871,
$B69881, $B69891, $B698A1). A word of zero ends a list, the word behind it is the list to go on with. The first row belongs to type $48, a maker of platforms, the second to type $4C, a drum that lets enemies out (docs/enemies1.md).

## What the disassembler had to learn (build/scratch/dispatch/disasm.patch)
1. A table named in `cfg/jump_tables.txt` whose dispatcher is decoded only through another table no longer stops the tool.
2. Code that the log saw **read as data** is decoded when code leads there. The animation interpreters read one byte before each step (`dey`, `lda $0000,y`), which
   is the last byte of the routine before a script; and all of $818000-$8186F0 is in the log as read, although three runs with a read callback found no reader (open).
3. `php ... plp` in one stretch gives the widths back, instead of ending the stretch.

## Checked by
- `make disasm && make`: the ROM matches.
- `tools/find_entries.py --verify`: no decoded code runs into undecoded bytes, no jump into the middle of an instruction or to undecoded ROM, no `brk/cop/wdm/stp`,
  every instruction seen running has the log's widths, every table has a reason for its end.
- Play of all 230 levels and the attract mode in the PC program with `MISSED=1` (3000 frames each): every address that ran outside the first log is decoded, with the widths it ran with.
- `build/scratch/dispatch/lua/pointers.lua` in the emulator notes the target of every indirect jump: random play (2 seeds, 5000 frames) and level 127 (3600 frames) used 53 of the
  139 jumps; every target seen is decoded and stands in a table or an entry file. Not sampled there: $81D93E/$81D974/$81D98F, $B697D6, $BDFD4C (the PC program ran the last two).

## Never used, or not reached by anything found
`tools/find_entries.py --gaps` lists every undecoded stretch of the code banks with what is known of it.
- $8081B4 (starts list $81EF), $8081FE and $808218 (steps without a list), $80894D, $80FE51-$80FFFF (draws numbers).
- $BCACA2-$BCB790: moves the camera and the current object with the pads, shows numbers; left from the makers (see docs/loader.md for the three that are decoded).
- $BFAD93-$BFAF80, $B89EA6-$B89F99, $B9AC8E, $B9ACC4, $B6FDB0-$B6FFFF, $BE9C0F, $BEDA72, $BFC5A5-$BFC706: decode cleanly and call known routines, but no table, script or
  instruction found names them. Probably dead; possibly a mechanism still missed.

## Open
- Who reads $818000-$8186F0 as data.
- The 54 words at $BFFF94 behind the levels' table.
- Bosses, map and endings were not played by a person or a script; their code is decoded from the tables above but only partly seen running.
