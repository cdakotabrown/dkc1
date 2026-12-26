# Kernel: start, frames, pads, brightness, loading a level
C: c/kernel.c. Names: cfg/labels.d/kernel.txt, cfg/ram.d/kernel.txt.

## A frame
The game has no main loop outside the NMI. `$1C` (FrameRoutine) holds what the NMI jumps to:

1. NMI $80A976 -> $80A97A: saves A X Y, reads $4210, switches the picture off for the uploads, `jmp ($001C)`.
2. The frame's routine does all of its work inside the NMI, sets the stack back to $01FF, and waits at a `wai` that loops for ever. The NMI never returns there.
3. In a level it is LevelFrame $8080A9. While its logic runs, `$1C` = $A98E: an NMI then only sets the brightness from $051A and returns with `rti`. The picture stays, the logic goes on: that is the lag.
   At the end `$1C` = $80A9 again, then `wai` $8080F5.
4. `jsr ($0508,x)` in LevelFrame runs the present step of a list: $8081C7 takes the list's address in A and starts at its first entry, $8081CF goes on to the next one. $050A = list, $050C = step, $0508 = routine.
5. `$1A6B` negative: LevelFrame does nothing but add $0100 to it; otherwise $1A6D is subtracted each frame. Probably slow motion; nobody has seen it yet.

A screen is started with `lda #routine; jmp $80C20B`: sets `$1C`, waits for the end of a pending NMI, switches NMI, pads and timer IRQ on ($4200 = $B1), waits.
$80810E does the same for a level with $4200 = $81. The start-up screen runs in bank $00 (the reset vector's), everything later in $80: watch both mirrors in the emulator.

Sixteen `wai`: $8080F5 level; screens: $80C0D4 $80C223 $80CEDD $80DB35 $80DF2E $80E128 $80E8BE $80EA54 $80EF8A $80F225 $80F2FF $80F3D1 $80F6B6 $80FB8C $80FC8A.
Some screens (frame routines $80DA98 $80DEAC $80EA43 $80FBFB) set the stack to $02FE, inside the buffer of sprites: what is left of it reaches sprites 54-63, at y = $F0 where looked at (title over water).

## Start ($808000)
Native mode, D = 0, FastROM, stack $01FF; resets the hardware registers ($80A8B7), clears VRAM ($80A8C2) and all of WRAM ($80A8E6); sound loader ($8AB0ED) and driver ($8AB133); looks for valid saves ($B8932D); first screen $80BA4E.

## Loading a level ($808279)
`$3E` = number of the level or room to load. With $0527 set (coming from the map) `$3E` is a place on the map, and $7EF9FC gives the entry for it. $81D102: a word of flags for each number, kept in $1E15.
$808301 then goes through the parts: tables by level number at $B9801E, $B981EA, $B983B6, lists in $80845B, and so on. The number has to be changed at $8082AF: that is where the tests jump into any level.
$BCBABD: from a room to the level it belongs to (table $BCBACA), used when a room is left.

## Pads
$0500/$0502 held, $0504/$0506 new in this frame; $050E/$0510 held and new of the one whose turn it is. `$42`: 0 one player, 1 and 2 the two games for two (which is which: open). A port whose serial read does not give 1 after the 16 buttons
has no pad: its buttons are cleared ($80C11B).

## Brightness
$051A = brightness for $2100, $051B = fade: 0 none, n = one step brighter every n frames, $80 | n = darker; $051C counts. $80AF85.

## Checks of the cartridge
$80E964: 2 KiB of SRAM must repeat (docs/ROM.md).

## Checked by
`tools/pclockstep.py`, 2026-12-24: random, attract and levels 1, 22, 30, 60: all WRAM after every logic frame, and the beam position, identical. `tools/ccheck.py kernel`: 11 routines, 266 of 268 instructions; whole plays with the C in place are identical (tools/playcheck.py, levels 1, 22, 60, 104, attract).

## Finishing, 2026-12-25 evening
Never compared before: 6 instructions; now 3, and these cannot be: the `wai` at $8080F5 and `wai`, `bra` at $80C223 are where a frame's logic ends; the runtime leaves there and never runs
them as part of a compared call (docs/frames.md). Closed: $8080E3 (the play time stays at 5999 minutes: invented calls of level_frame with the time one frame before the limit, 0 differences);
$80C147-$80C14A (no pad in the first port: a copy of the program whose port $4016 answers $40 instead of $41, recording attract: 927 real calls compared, 0 differences, 41 of 41 instructions).
`tools/test.py --only c-kernel`: 11 PASS of 11, 0 FAIL; `tools/results.py kernel`: 0 of 11. Nothing in c/kernel.c was changed.

## Open
What $057D, $0579, $057F hold bit by bit ($0579/0040 stops the play time: probably pause). The steps of a level's list.
