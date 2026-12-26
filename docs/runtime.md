# The runtime: what the console's bus gives, transfers, the NMI's switch, C that leaves
Area `runtime` (pc/src/bus.c, timing.c, run.c, native.c; tools/recomp.py). Written 2026-12-25. Open bus, transfers and chunks are from ../dkc3 (its docs/runtime.md has the
long form), `leave_to()` from ../dkc2. The reference is Mesen2, not a console.

## What a read gets where nothing answers
One byte, `snes.open_bus`, is what was last on the bus: set by every read of the CPU, data or code, except from `$4000-$4FFF` of the register banks, and by every byte of a DMA or HDMA;
not by a write of the CPU. It is read at `$2200-$3FFF`, `$5000-$7FFF` (no battery memory there), at registers that cannot be read, and in the bits that a register does not have. The
two halves of the video chip keep the last byte read from them (`snes.ppu1_bus`, `ppu2_bus`). `$43x0-$43xB` are `$FF` at power-on, `$4201` comes back at `$4213`.
Code outside the ROM is fetched at the speed of its memory (`code_speed_at()`).

What the game does with it: `lda $7FFC` at $80DAB6 (the title over water) is the listing's only absolute read of such a place; its value decides nothing. The unused bits of `$4212` are
read in the loops that wait for the pads ($80C11B, $80C180) and masked out. `$2137` is read at $80A319, but only the line (`$213D`) after it.

**Readable C** that reads such a place with `mem8()` cannot know the byte: it depends on the instruction. In the *invented* calls of tools/ccheck.py both sides therefore get 0 there
(`bus_watch` bit 16, pc/src/native.c); in the game's own calls nothing is left out. `NATIVE_BUS=report` takes the 0 away and shows the C that gets there (33 routines on 2026-12-25).

## Transfers over the console's own registers
A DMA or HDMA reaches neither `$21xx` nor `$420B`, `$420C`, `$43xx` over the address bus: a read gives the bus's byte, a write is lost. Between work RAM and its own port `$2180` nothing is moved. When a
DMA begins, the bus holds the opcode behind the write to `$420B`; without the console's timing it comes from `snes.next_op`. No recording of the game does any of this (counted 2026-12-25).

## $4200 switched on while the blank's flag stands
On the console the NMI comes at once if the write falls into a blank. Without console timing the flag stands until the next picture, through loads of several frames, and no rule tells
the two apart. ../dkc2's is used: at once only in the first 37 lines. Measured 2026-12-25 on all 108 recordings (original's code, low WRAM after every logic frame, `--enhanced` against
`--parity`): 61304 of 633760 frames differ without the rule, 58384 with it; 75 recordings nearer, 11 further off (the level that ends in `beat224`, `beat228`, `playlevel227`: about 340 frames each), 22 equal.
Of 204 times that the game switches the NMI on under a standing flag, the console sends it at once in 28; the old rule decides 176 of them wrongly, dkc2's 40. The readable C takes no time, so it
decides otherwise than the original's code in 149 of them; no memory differed by that (`replaycheck.py --every 1`: 100 of 100 recordings identical). Parity mode is not touched: it knows the line.

`tools/check_bus.py` (reads, dma, hdma, nmi) is the test of these three sections: our own code, run by Mesen2 and by the program.

## C for a routine that does not return, or sometimes does not
c/game.h, `leave_to()`: kinds `JMP`, `RTS_OR_JMP`, `RTL_OR_JMP` in the NATIVE line; `GO` and `IRQ` (docs/frames.md) stay as they are. The kind stands in c/native_table.c, which is
generated: tools/variant.py cannot change it. First routine to use it: `wait_for_end_of_credits` ($81D5EA, docs/ground.md).
