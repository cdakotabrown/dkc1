#!/usr/bin/env python3
"""Reads all songs and effects in the ROM the way the sound CPU's driver does. docs/sound.md

  tools/spcsong.py                 follows every channel of all songs and every effect; which commands are used how often; what is left over
  tools/spcsong.py --dump          writes them as text to build/sound/songs/ (the game's music: stays in build/)
  tools/spcsong.py --samples       the samples and the songs' lists
  tools/spcsong.py --facts         what follows from the data for the driver's quirks: samples that are not loaded, notes with leftovers of the song before

A channel is followed step by step, with its calls, until it ends or comes to a place in a state it was in before. Exit code 1 if one leads to an unknown
command, out of its block, or to more calls inside each other than the driver has places for.
"""
import argparse, collections, pathlib, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
ROM = (ROOT / "baserom/game.sfc").read_bytes()
SONGS, SONG_COUNT, SONG_SAMPLES, COMMON, SAMPLES, EFFECTS = 0x8AB15E, 27, 0x8AB212, 0x8AB24A, 0x89FF00, 0xC92D95

# number: (name, operands). Operands: b = byte, s = signed byte, a = address, n = sample, l = length (1 or 2 bytes, see 2B/2C), P = table of addresses, one for each part
COMMANDS = {
    0x00: ("end", ""), 0x01: ("sample", "n"), 0x02: ("volume", "ss"), 0x03: ("goto", "a"), 0x04: ("call", "ba"), 0x05: ("return", ""),
    0x06: ("length", "l"), 0x07: ("length_off", ""), 0x08: ("slide_up", "bbbsb"), 0x09: ("slide_down", "bbbsb"), 0x0A: ("slide_off", ""),
    0x0B: ("tempo", "b"), 0x0C: ("tempo_add", "s"), 0x0D: ("vibrato", "bbs"), 0x0E: ("vibrato_off", ""), 0x0F: ("vibrato_late", "bbsb"),
    0x10: ("envelope", "bb"), 0x11: ("main_volume", "bb"), 0x12: ("fine", "s"), 0x13: ("transpose", "s"), 0x14: ("transpose_add", "s"),
    0x15: ("echo", "sss"), 0x16: ("echo_on", ""), 0x17: ("echo_off", ""), 0x18: ("echo_filter", "ssssssss"), 0x19: ("noise_clock", "b"),
    0x1A: ("noise_on", ""), 0x1B: ("noise_off", ""), 0x1C: ("keep_1", "ssbb"), 0x1D: ("keep_2", "ssbb"), 0x1E: ("keep_3", "ssbb"),
    0x1F: ("keep_4", "ssbb"), 0x20: ("keep_5", "ssbb"), 0x21: ("take_1", ""), 0x22: ("take_2", ""), 0x23: ("take_3", ""), 0x24: ("take_4", ""),
    0x25: ("take_5", ""), 0x26: ("swing_up", "bbbs"), 0x27: ("swing_down", "bbbs"), 0x28: ("sample_volume", "nss"), 0x29: ("fade_out", "b"),
    0x2A: ("clock", "b"), 0x2B: ("long_lengths", ""), 0x2C: ("short_lengths", ""), 0x2D: ("goto_part", "P"), 0x2E: ("part", "b"),
    0x2F: ("tremolo", "bbsb"), 0x30: ("tremolo_off", ""),
}


def at(address): return address & 0x3FFFFF
def word(p): return ROM[p] | ROM[p + 1] << 8
def long(p): return word(p) | ROM[p + 2] << 16


class Block:
    """a block with its head, as it lies in the sound memory"""
    def __init__(self, address):
        p = at(address)
        self.rom, self.size, self.to = address, word(p), word(p + 2)
        self.data = ROM[p + 4:p + 4 + self.size]
        self.end = self.to + self.size

    def __contains__(self, a): return self.to <= a < self.end
    def byte(self, a):
        if a not in self: raise IndexError(f"${a:04X} is outside of the block ${self.to:04X}-${self.end - 1:04X}")
        return self.data[a - self.to]
    def word(self, a): return self.byte(a) | self.byte(a + 1) << 8


class Channel:
    """one channel followed from its start"""
    def __init__(self, block, start, part=0):
        self.block, self.start, self.part = block, start, part
        self.lines, self.used, self.count, self.end, self.fault = {}, set(), collections.Counter(), None, None
        self.steps, self.depth, self.notes, self.samples, self.facts = 0, 0, set(), set(), collections.Counter()
        self.takes, self.beyond, self.fresh, self.leftover = set(), set(), {0x01, 0x02, 0x10}, set()
        try: self.follow()
        except (IndexError, ValueError) as e: self.fault = str(e)

    def follow(self):
        b, pc, stack, wide, fixed, trans, seen = self.block, self.start, [], False, 0, 0, {}
        self.high = 0
        while True:
            state = (pc, tuple(stack), wide, fixed, trans, self.part)
            if state in seen:
                self.end = f"repeats from ${pc:04X}, after {self.steps} steps, {self.steps - seen[state]} each time"
                return
            seen[state] = self.steps
            if len(seen) > 400000: raise ValueError("does not come to an end")
            op, p = b.byte(pc), pc + 1
            if op >= 0x80:
                place = ((op & 0x7F) + trans) & 0x7F if op > 0x80 else None
                text = "rest" if op == 0x80 else f"note {op - 0x80:02X}" + (f" (place {place})" if trans else "")
                if fixed & 0xFF: n = fixed
                else:
                    if fixed: self.facts["fixed length with low byte 0"] += 1
                    n = b.byte(p); p += 1
                    if wide: n = n << 8 | b.byte(p); p += 1
                if n == 0: self.facts["length 0"] += 1
                if fixed and not wide and self.high: self.facts["short fixed length with an old high byte"] += 1
                if place is not None:
                    self.leftover |= self.fresh
                    self.notes.add(place)
                    if place > 61: self.beyond.add((pc, place))
                self.steps += max(n, 1)
                self.note(pc, p, f"{text}, {n}")
                pc = p
                continue
            if op not in COMMANDS: raise ValueError(f"${pc:04X}: unknown command {op:02X}")
            name, form = COMMANDS[op]
            args, shown = [], []
            for f in form:
                if f == "a": v = b.word(p); p += 2; shown.append(f"${v:04X}")
                elif f == "l":
                    v = b.byte(p); p += 1
                    if wide: v = v << 8 | b.byte(p); p += 1
                    shown.append(str(v))
                elif f == "P": v = b.word(p + 2 * self.part); shown.append(f"part {self.part}: ${v:04X}"); self.used.update((p + 2 * self.part, p + 2 * self.part + 1))
                else:
                    v = b.byte(p); p += 1
                    if f == "s" and v > 127: v -= 256
                    shown.append(str(v) if f == "s" else f"${v:02X}")
                    if f == "n": self.samples.add(v)
                args.append(v)
            self.note(pc, p, f"{name} {', '.join(shown)}", op)
            self.fresh -= {op} | ({0x01, 0x02} if op == 0x28 else set())
            if op == 0x06 and wide: self.high = args[0] >> 8
            if op == 0x07: self.high = 0
            if op == 0x00: self.end = f"ends after {self.steps} steps"; return
            if op == 0x03: p = args[0]
            elif op == 0x04:
                stack.append([args[0], pc, p]) ; p = args[1]
                self.depth = max(self.depth, len(stack))
                stack[-1] = tuple(stack[-1])
                if len(stack) > 8: raise ValueError(f"${pc:04X}: more than 8 calls")
            elif op == 0x05:
                if not stack: raise ValueError(f"${pc:04X}: return without a call")
                times, back, after = stack.pop()
                times = (times - 1) & 0xFF
                if times: stack.append((times, back, after)); p = b.word(back + 2)
                else: p = after
            elif op == 0x06: fixed = args[0]
            elif op == 0x07: fixed = 0
            elif op == 0x13: trans = args[0] & 0xFF
            elif op == 0x14: trans = (trans + args[0]) & 0xFF
            elif op == 0x2B: wide = True
            elif op == 0x2C: wide = False
            elif op == 0x2D: p = args[0]
            elif op == 0x2E: self.part = args[0]
            if 0x21 <= op <= 0x25: self.takes.add(op)
            pc = p

    def note(self, pc, end, text, op=None):
        if pc not in self.lines: self.lines[pc] = text; self.count[op if op is not None else "note"] += 1
        self.used.update(range(pc, end))


def song(n):
    b = Block(long(at(SONGS) + 3 * n))
    return b, [Channel(b, b.word(b.to + 2 * k)) for k in range(8)], b.byte(b.to + 16), b.byte(b.to + 17)


def effects():
    b = Block(EFFECTS)
    count, first = 0, b.end                                 # the table ends where the lowest effect begins: the order in memory is not that of the numbers
    while b.to + 2 * count < first:
        first = min(first, b.word(b.to + 2 * count))
        count += 1
    return b, [Channel(b, b.word(b.to + 2 * k)) for k in range(count)]


def sample_list(address):
    p, got = at(address), []
    while word(p) != 0xFFFF: got.append(word(p)); p += 2
    return got


def gaps(block, used):
    out = []
    for a in range(block.to, block.end):
        if a in used: continue
        if out and out[-1][1] == a - 1: out[-1][1] = a
        else: out.append([a, a])
    return out


def facts_of_data(common):
    names = {0x01: "sample", 0x02: "volume", 0x10: "envelope"}
    _, fx = effects()
    print("effects with samples that are not among the common ones, and the songs whose lists lack them:")
    lists = [set(common) | set(sample_list(0x8A0000 | word(at(SONG_SAMPLES) + 2 * n))) for n in range(SONG_COUNT)]
    for n, c in enumerate(fx):
        for x in sorted(c.samples - set(common)): print(f"  effect {n:02X}, sample {x}: not in songs " + " ".join(f"{k:02X}" for k in range(SONG_COUNT) if x not in lists[k]))
    print("channels that play a note before they set all of sample, volume, envelope:")
    for n in range(SONG_COUNT):
        for k, c in enumerate(song(n)[1]):
            if c.leftover: print(f"  song {n:02X} channel {k}: {', '.join(names[x] for x in sorted(c.leftover))}")
    for n, c in enumerate(fx):
        if c.leftover: print(f"  effect {n:02X}: {', '.join(names[x] for x in sorted(c.leftover))}")
    print("channels 4-7 that say nothing about echo:", ", ".join(f"{n:02X}/{k}" for n in range(SONG_COUNT) for k, c in enumerate(song(n)[1]) if k > 3 and not (c.count[0x16] or c.count[0x17])))
    print("channels 0-3 that say nothing about echo:", ", ".join(f"{n:02X}/{k}" for n in range(SONG_COUNT) for k, c in enumerate(song(n)[1]) if k < 4 and not (c.count[0x16] or c.count[0x17])))
    print("channels that change something for all:")
    for n in range(SONG_COUNT):
        for k, c in enumerate(song(n)[1]):
            got = [COMMANDS[x][0] for x in (0x0B, 0x0C, 0x29, 0x2E) if c.count[x]]
            if got: print(f"  song {n:02X} channel {k}: {' '.join(got)}")
    print("echo, clock, main volume, by song:")
    for n in range(SONG_COUNT):
        b, ch, tempo, _ = song(n)
        print(f"  {n:02X}: " + "; ".join(t for c in ch for a, t in sorted(c.lines.items()) if t.split()[0] in ("clock", "main_volume", "echo", "tempo", "tempo_add")))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dump", action="store_true")
    ap.add_argument("--samples", action="store_true")
    ap.add_argument("--facts", action="store_true")
    o = ap.parse_args()
    out = ROOT / "build/sound/songs"
    if o.dump: out.mkdir(parents=True, exist_ok=True)
    common = sample_list(COMMON)
    if o.facts: return facts_of_data(common)
    if o.samples:
        print("common:", len(common), "samples:", " ".join(map(str, common)))
        for n in range(SONG_COUNT + 1):
            print(f"list {n:02X}:", " ".join(map(str, sample_list(0x8A0000 | word(at(SONG_SAMPLES) + 2 * n)))))
        for n in range(70):
            a = long(at(SAMPLES) + 3 * n); p = at(a)
            loop, size = word(p), word(p + 2)
            ends = [k for k in range(0, size, 9) if ROM[p + 4 + k] & 1]
            print(f"sample {n:2}: ${a:06X} loop {loop:5} size {size:5} rest {size % 9} loop-rest {loop % 9} end blocks {ends[:3]} of {size - 9 if size % 9 == 0 else '?'} flags {ROM[p + 4 + ends[0]] & 3 if ends else None}")
        return 0
    total, faults, where = collections.Counter(), 0, collections.defaultdict(set)
    facts = collections.Counter()

    def report(name, block, channels, used, extra=""):
        nonlocal faults
        text = [f"{name}: ${block.rom:06X}, {block.size} bytes to ${block.to:04X} {extra}"]
        for k, c in enumerate(channels):
            total.update(c.count); facts.update(c.facts)
            for op in c.count: where[op].add(name)
            used |= c.used
            faults += c.fault is not None
            text.append(f"  {k:2X}: ${c.start:04X} {c.fault and 'FAULT ' + c.fault or c.end}; calls {c.depth} deep; notes {min(c.notes, default='-')}-{max(c.notes, default='-')}; samples {sorted(c.samples)}"
                        + (f"; notes beyond the table of pitches: {len(c.beyond)}, first ${min(c.beyond)[0]:04X}, places {sorted({q for _, q in c.beyond})}" if c.beyond else ""))
        text.append("  left over: " + (", ".join(f"${a:04X}-${b:04X}" for a, b in gaps(block, used)) or "nothing"))
        print("\n".join(text))
        if o.dump:
            lines = {}
            for k, c in enumerate(channels):
                for a, t in c.lines.items(): lines[a] = t
            starts = collections.defaultdict(list)
            for k, c in enumerate(channels): starts[c.start].append(k)
            with open(out / (name.replace(" ", "_") + ".txt"), "w") as f:
                f.write("\n".join(text) + "\n\n")
                for a in sorted(lines):
                    if a in starts: f.write(f"channel {', '.join(f'{k:X}' for k in starts[a])}:\n")
                    f.write(f"  {a:04X}  {lines[a]}\n")

    for n in range(SONG_COUNT):
        b, ch, tempo, fx = song(n)
        lists = set(common) | set(sample_list(0x8A0000 | word(at(SONG_SAMPLES) + 2 * n)))
        missing = set().union(*(c.samples for c in ch)) - lists
        report(f"song {n:02X}", b, ch, set(range(b.to, b.to + 18)), f"tempo {tempo}, effects' tempo {fx}" + (f"; samples not in its lists: {sorted(missing)}" if missing else ""))
    b, ch = effects()
    missing = set().union(*(c.samples for c in ch)) - set(common)
    report("effects", b, ch, set(range(b.to, b.to + 2 * len(ch))), f"{len(ch)} effects" + (f"; samples not among the common ones: {sorted(missing)}" if missing else ""))
    print("\ncommand  uses  in")
    for op in ["note", *COMMANDS]:
        w = where[op]
        print(f"{op if op == 'note' else f'{op:02X} ' + COMMANDS[op][0]:18} {total[op]:6}  {len(w - {'effects'})} songs{', effects' if 'effects' in w else ''}")
    print(dict(facts))
    print(f"{SONG_COUNT * 8} channels of {SONG_COUNT} songs, {len(ch)} effects; {faults} faults")
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
