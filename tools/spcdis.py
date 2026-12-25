#!/usr/bin/env python3
"""Disassembles the sound CPU's program (SPC700) from the ROM. docs/sound.md

  tools/spcdis.py                 writes build/sound/<block>.s and checks: code and data do not overlap, no code leads into data, nothing is left over
  tools/spcdis.py --check         only the checks
  tools/spcdis.py --at 05E8 40    raw, from an address of the sound memory (hexadecimal), so many instructions; for looking at what is not known yet

Names, tables and blocks: cfg/spc.d/ (its head explains the format). The output holds the game's code and stays in build/. Exit code 1 if a check finds something.
"""
import argparse, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ROM = ROOT / "baserom/game.sfc"
CFG = ROOT / "cfg/spc.d"

# operands: d = direct page, a = absolute, i = immediate, r = relative, b = bit of an address of 13 bits, u = page $FF. In the order in which they are written, not stored.
COLS = {4: "a,d", 5: "a,!a", 6: "a,(x)", 7: "a,[d+x]", 8: "a,#i", 9: "d,<d"}
COLS1 = {4: "a,d+x", 5: "a,!a+x", 6: "a,!a+y", 7: "a,[d]+y", 8: "d,#i", 9: "(x),(y)"}
OPS = {}
for hi, name in enumerate(["or", "and", "eor", "cmp", "adc", "sbc"]):
    for lo in range(4, 10):
        OPS[hi * 0x20 + lo] = name + " " + COLS[lo]
        OPS[hi * 0x20 + 0x10 + lo] = name + " " + COLS1[lo]
for hi, name in enumerate(["asl", "rol", "lsr", "ror", "dec", "inc"]):
    OPS[hi * 0x20 + 0x0B] = name + " d"
    OPS[hi * 0x20 + 0x0C] = name + " !a"
    OPS[hi * 0x20 + 0x1B] = name + " d+x"
    OPS[hi * 0x20 + 0x1C] = name + " a"
for n in range(16):
    OPS[n * 0x10 + 1] = f"tcall {n}"
for n in range(8):
    OPS[n * 0x20 + 0x02] = f"set1 d.{n}"
    OPS[n * 0x20 + 0x12] = f"clr1 d.{n}"
    OPS[n * 0x20 + 0x03] = f"bbs d.{n},r"
    OPS[n * 0x20 + 0x13] = f"bbc d.{n},r"
    OPS[n * 0x20 + 0x10] = ["bpl", "bmi", "bvc", "bvs", "bcc", "bcs", "bne", "beq"][n] + " r"
    OPS[n * 0x20] = ["nop", "clrp", "setp", "clrc", "setc", "ei", "di", "clrv"][n]
OPS.update({
    0x0A: "or1 c,b", 0x0D: "push psw", 0x0E: "tset1 !a", 0x0F: "brk", 0x1A: "decw d", 0x1D: "dec x", 0x1E: "cmp x,!a", 0x1F: "jmp [!a+x]",
    0x2A: "or1 c,/b", 0x2D: "push a", 0x2E: "cbne d,r", 0x2F: "bra r", 0x3A: "incw d", 0x3D: "inc x", 0x3E: "cmp x,d", 0x3F: "call !a",
    0x4A: "and1 c,b", 0x4D: "push x", 0x4E: "tclr1 !a", 0x4F: "pcall u", 0x5A: "cmpw ya,d", 0x5D: "mov x,a", 0x5E: "cmp y,!a", 0x5F: "jmp !a",
    0x6A: "and1 c,/b", 0x6D: "push y", 0x6E: "dbnz d,r", 0x6F: "ret", 0x7A: "addw ya,d", 0x7D: "mov a,x", 0x7E: "cmp y,d", 0x7F: "reti",
    0x8A: "eor1 c,b", 0x8D: "mov y,#i", 0x8E: "pop psw", 0x8F: "mov d,#i", 0x9A: "subw ya,d", 0x9D: "mov x,sp", 0x9E: "div ya,x", 0x9F: "xcn a",
    0xAA: "mov1 c,b", 0xAD: "cmp y,#i", 0xAE: "pop a", 0xAF: "mov (x)+,a", 0xBA: "movw ya,d", 0xBD: "mov sp,x", 0xBE: "das a", 0xBF: "mov a,(x)+",
    0xC4: "mov d,a", 0xC5: "mov !a,a", 0xC6: "mov (x),a", 0xC7: "mov [d+x],a", 0xC8: "cmp x,#i", 0xC9: "mov !a,x", 0xCA: "mov1 b,c", 0xCB: "mov d,y",
    0xCC: "mov !a,y", 0xCD: "mov x,#i", 0xCE: "pop x", 0xCF: "mul ya", 0xD4: "mov d+x,a", 0xD5: "mov !a+x,a", 0xD6: "mov !a+y,a", 0xD7: "mov [d]+y,a",
    0xD8: "mov d,x", 0xD9: "mov d+y,x", 0xDA: "movw d,ya", 0xDB: "mov d+x,y", 0xDC: "dec y", 0xDD: "mov a,y", 0xDE: "cbne d+x,r", 0xDF: "daa a",
    0xE4: "mov a,d", 0xE5: "mov a,!a", 0xE6: "mov a,(x)", 0xE7: "mov a,[d+x]", 0xE8: "mov a,#i", 0xE9: "mov x,!a", 0xEA: "not1 b", 0xEB: "mov y,d",
    0xEC: "mov y,!a", 0xED: "notc", 0xEE: "pop y", 0xEF: "sleep", 0xF4: "mov a,d+x", 0xF5: "mov a,!a+x", 0xF6: "mov a,!a+y", 0xF7: "mov a,[d]+y",
    0xF8: "mov x,d", 0xF9: "mov x,d+y", 0xFA: "mov d,<d", 0xFB: "mov y,d+x", 0xFC: "inc y", 0xFD: "mov y,a", 0xFE: "dbnz y,r", 0xFF: "stop",
})
assert len(OPS) == 256
ENDS = {0x1F, 0x2F, 0x5F, 0x6F, 0x7F, 0xEF, 0xFF, 0x0F}         # nothing goes on behind these


class Ins:
    """One instruction: bytes, text, where it can go, which addresses it names"""
    def __init__(self, mem, pc, names):
        op = mem[pc]
        form = OPS[op]
        mnem, _, args = form.partition(" ")
        args = [a for a in args.split(",") if a]
        n = 1
        self.jump = self.call = self.table = None
        self.refs = []
        byte = lambda: mem[(pc + n) & 0xFFFF]
        got = [None] * len(args)
        # stored order: with "d,#i" and "d,<d" the source comes first; everything else in the written order
        order = range(len(args))
        if op & 0x0F in (8, 9) and op & 0x10 and args[0] == "d" or args[-1:] == ["<d"] or op == 0x8F:
            order = [1, 0]
        for k in order:
            a = args[k]
            if a.startswith("d.") or a in ("d", "<d", "d+x", "d+y", "[d+x]", "[d]+y"):
                self.refs.append(byte())
                got[k] = a.replace("<d", "d").replace("d", names(byte(), True), 1)
                n += 1
            elif "!a" in a:
                w = byte() | mem[(pc + n + 1) & 0xFFFF] << 8
                n += 2
                got[k] = a.replace("!a", names(w, False), 1)
                if op == 0x3F: self.call = w
                elif op == 0x5F: self.jump = w
                elif op == 0x1F: self.table = w
                else: self.refs.append(w)
            elif a == "#i":
                got[k] = f"#${byte():02X}"
                n += 1
            elif a == "r":
                rel = byte()
                n += 1
                self.jump = (pc + n + rel - (rel >> 7 << 8)) & 0xFFFF
                got[k] = names(self.jump, False)
            elif a == "u":
                self.call = 0xFF00 | byte()
                got[k] = names(self.call, False)
                n += 1
            elif a in ("b", "/b"):
                w = byte() | mem[(pc + n + 1) & 0xFFFF] << 8
                n += 2
                got[k] = a.replace("b", names(w & 0x1FFF, False) + f".{w >> 13}")
                self.refs.append(w & 0x1FFF)
            else:
                got[k] = a
        self.pc, self.op, self.size, self.ends = pc, op, n, op in ENDS
        self.text = (mnem + " " + ", ".join(got)).strip()


class Cfg:
    def __init__(self):
        self.blocks, self.names, self.notes, self.tables, self.entries, self.jumps = [], {}, {}, [], [], set()
        for path in sorted(CFG.glob("*.txt")):
            for num, line in enumerate(path.read_text().splitlines(), 1):
                text, _, note = line.partition(";")
                w = text.split()
                if not w: continue
                note = note.strip()
                try:
                    if w[0] == "block": self.blocks.append((w[1], int(w[2], 16), int(w[3], 16), int(w[4], 16)))
                    elif w[0] == "entry": self.entries.append(int(w[1], 16)); self.name(int(w[1], 16), w[2], note)
                    elif w[0] == "table": self.tables.append((int(w[1], 16), w[2], int(w[3]), w[4], note)); self.name(int(w[1], 16), w[4], "")
                    elif w[0] == "jump":
                        if not note: raise ValueError("a jump needs a reason")
                        self.jumps.add(int(w[1], 16))
                    elif w[0] in ("code", "ram"): self.name(int(w[1], 16), w[2], note)
                    else: raise ValueError(w[0])
                    if w[0] == "table" and not note: raise ValueError("a table needs the reason for its end")
                except (ValueError, IndexError) as e:
                    sys.exit(f"{path}:{num}: {e}: {line}")

    def name(self, at, name, note):
        if at in self.names or name in self.names.values(): sys.exit(f"cfg/spc.d: name twice: {at:04X} {name}")
        self.names[at] = name
        if note: self.notes[at] = note


def rom_block(rom, at, size):
    return rom[at & 0x3FFFFF:(at & 0x3FFFFF) + size]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--check", action="store_true")
    p.add_argument("--at", nargs=2)
    o = p.parse_args()
    rom, cfg = ROM.read_bytes(), Cfg()
    mem, inside = bytearray(0x10000), {}
    for name, at, size, to in cfg.blocks:
        mem[to:to + size] = rom_block(rom, at, size)
        for a in range(to, to + size): inside[a] = name
    labels = {}

    def names(a, direct):
        if a in cfg.names: return cfg.names[a]
        if a - 1 in cfg.names and a not in inside: return cfg.names[a - 1] + "+1"
        if a in labels: return labels[a]
        return f"${a:02X}" if direct else f"${a:04X}"

    if o.at:
        pc = int(o.at[0], 16)
        for _ in range(int(o.at[1])):
            i = Ins(mem, pc, names)
            print(f"{pc:04X}  {mem[pc:pc + i.size].hex(' '):9}  {i.text}")
            pc += i.size
        return 0

    faults = []
    data = {}
    todo = list(cfg.entries)
    for at, kind, count, name, why in cfg.tables:
        size = {"byte": 1, "word": 2, "code": 2}[kind]
        for a in range(at, at + size * count):
            if a in data: faults.append(f"{a:04X}: in two tables")
            data[a] = name
        if kind == "code":
            for k in range(count):
                w = mem[at + 2 * k] | mem[at + 2 * k + 1] << 8
                if w: todo.append(w); labels.setdefault(w, f"L_{w:04X}")
    code = {}
    while todo:
        pc = todo.pop()
        if pc in code: continue
        if pc not in inside: faults.append(f"code leads to {pc:04X}, outside of all blocks"); continue
        i = Ins(mem, pc, names)
        code[pc] = i
        for t in (i.jump, i.call):
            if t is not None:
                labels.setdefault(t, f"L_{t:04X}")
                todo.append(t)
        if i.table is not None:
            if pc not in cfg.jumps and not any(t[0] == i.table and t[1] == "code" for t in cfg.tables): faults.append(f"{pc:04X}: jump through {i.table:04X}, which is no code table in cfg/spc.d")
        if not i.ends: todo.append(pc + i.size)
    owner = {}
    for pc, i in code.items():
        for a in range(pc, pc + i.size):
            if a in owner and owner[a] != pc: faults.append(f"{pc:04X} and {owner[a]:04X} overlap")
            if a in data: faults.append(f"{pc:04X}: code in table {data[a]}")
            owner[a] = pc
    lost = [a for a in sorted(inside) if a not in owner and a not in data]
    runs = []
    for a in lost:
        if runs and runs[-1][1] == a - 1: runs[-1][1] = a
        else: runs.append([a, a])
    faults += [f"{a:04X}-{b:04X}: neither code nor a table ({b - a + 1} bytes)" for a, b in runs]
    for at, name in cfg.names.items():
        if at in inside and at in owner and owner[at] != at: faults.append(f"{name} {at:04X} is inside an instruction")
    for f in sorted(set(faults)): print(f)
    if not o.check:
        out = ROOT / "build/sound"
        out.mkdir(parents=True, exist_ok=True)
        for name, at, size, to in cfg.blocks:
            lines, a = [f"; {name}: ${at:06X}, ${size:X} bytes, to ${to:04X}. Made by tools/spcdis.py; holds the game's code: stays in build/"], to
            starts = {t[0]: t for t in cfg.tables}
            while a < to + size:
                if a in cfg.names or a in labels:
                    lines += [""] if a in cfg.names else []
                    lines.append(names(a, False) + ":" + (f"    ; {cfg.notes[a]}" if a in cfg.notes else ""))
                if a in code:
                    i = Ins(mem, a, names)
                    lines.append(f"    {i.text:44}; {a:04X}  {mem[a:a + i.size].hex(' ')}")
                    a += i.size
                elif a in starts:
                    _, kind, count, _, why = starts[a]
                    lines.append(f"    ; {count} {kind}; ends: {why}")
                    step = 1 if kind == "byte" else 2
                    for k in range(0, count, 8):
                        row = range(a + step * k, a + step * min(k + 8, count), step)
                        lines.append(f"    {'.byte' if step == 1 else '.word'} " + ", ".join(
                            f"${mem[r]:02X}" if step == 1 else names(mem[r] | mem[r + 1] << 8, False) for r in row) + f"    ; {row[0]:04X}")
                    a += step * count
                else:
                    b = next(r for r in runs if r[0] <= a <= r[1])[1] + 1
                    lines += [f"    .byte " + ", ".join(f"${v:02X}" for v in mem[r:min(r + 16, b)]) + f"    ; {r:04X} ?" for r in range(a, b, 16)]
                    a = b
            (out / f"{name}.s").write_text("\n".join(lines) + "\n")
    total = len(inside)
    print(f"{len(code)} instructions, {len(owner)} bytes; {len(cfg.tables)} tables, {len(data)} bytes; left over {len(lost)} of {total}; {len(set(faults))} findings")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
