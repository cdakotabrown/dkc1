# The cartridge

| | | source |
|---|---|---|
| title in the header | DONKEY KONG COUNTRY | tools/rominfo.py |
| game code, maker, version | 8X, "01" (extended header), 2 (Rev 2) | header |
| region, year | USA, NTSC; 1994 (from the project's brief) | header |
| size | 4,194,304 bytes, no copier header | file |
| SHA-1 | `cd606e77ab2034438e06891cd2d067dad69b4d1a` | sha1sum |
| checksum | $2BCC, valid | rominfo.py |
| mapping, speed | HiROM, FastROM (map mode $31; $420D = 1) | header, tools/lua/modes.lua |
| chips | none (type $02) | header |
| SRAM, battery | 2 KiB with battery, used at $30/$B0:6000 | header, code at $80E964 and $B8932D |
| vectors | reset $8000, NMI $A976 (to $80A97A), IRQ $A99E (sei, rti) | header, disassembly |
| wait for the next frame | 16 `wai`; the one of the levels is $8080F5. Nine were seen running, the others belong to screens nobody has reached yet | disassembly, modes.lua with WAITS |
| where the logic runs | inside the NMI: it jumps through the pointer at $1C. The level's frame starts at $8080A9, which sets the stack back to $01FF | disassembly |
| code in RAM | none seen | ram_exec.lua: 6000 frames of play, 6000 of attract. That the script reports at all was shown with a ROM address (play only) |
| BG modes | 0, 1, 3, 5 (hi-res, "Nintendo presents"), 7, 9 (mode 1 with BG3 in front) | modes.lua, pictures |
| HDMA, IRQ | channels 1-4 seen; $4200 = $B1 in places, so the timer IRQ is switched on, but its handler does nothing | modes.lua, disassembly |
| sound | small loader (40 bytes) to sound RAM $04B8, then the driver: $D7B bytes from $8AA372 to $04E8. Upload code $8AB0ED | disassembly, sound RAM at frame 2499: 3404 of 3451 bytes equal, the others all in $04E8-$052D |
| driver's family | unknown. 639 of its 3451 bytes also occur in DKC2's driver in runs of 8 or more: probably related, not the same | comparison of the two ROMs |
| code so far | 50,013 instructions, 118,758 bytes, 16,867 of them only inferred, in banks $80 $81 $8A $B5 $B6 $B8 $B9 $BB $BC $BD $BE $BF | make disasm, 2026-12-24, all levels played once |

## What fits the method
No chip, no code in RAM seen, few places where a frame ends, input read in few places ($80A269, $80C184). It is built like DKC2, for which recompiler, runtime and lockstep exist in `../dkc2`.

## What needs extra work
- Logic inside the NMI, and a `wai` that a masked IRQ can end. Solved in DKC2's runtime; to be checked here.
- Modes 3, 5 and 7. The kit's renderers lack them, DKC2's has them.
- **Check of the cartridge at $80E964**: it writes to $30:6859 and expects the value at $30:6059, so the 2 KiB of SRAM must repeat. Otherwise it goes to another screen ($80E9D1, probably a warning about copies).
  The program must mirror the SRAM.
- D is moved in banks $81 and $B5, the serial pad ports ($4016/$4017) are read at $80C12B-$80C16C.

## Open
- Levels, menus, map, bosses and endings beyond the first level are not in the coverage log yet.
- What the timer IRQ is switched on for.

## Results of the tool checks (2026-12-24)
The tools are copies of the builds in `../dkc2` (same pinned commits: cc65 77b6484, Mesen2 b9fa69d). `tools/setup.sh` ran and found them; **building them from nothing was not tried here**.

| check | result |
|---|---|
| `tools/bin/ca65 --version` | `ca65 V2.19 - Git 77b648461` |
| hello.lua, line at frame 60 | `HELLO frame 60` |
| all WRAM at frame 1000, seed 1 twice | `13722296`, `13722296` |
| seed 2; no input | `92B2BB14`; `FBE51E86` |
| `tools/shots.py`, seeds 1, 2 and attract | logos, title, first level; the game is played |
| `make` | `OK: build/game.sfc matches` |
