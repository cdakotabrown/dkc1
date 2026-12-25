#!/usr/bin/env python3
"""Reads what belongs to a level or room (1-229): which pictures it loads, its lists of objects and bananas, the zones of the camera, where it begins. docs/formats.md

  tools/data_levels.py                   one line for each level
  tools/data_levels.py 22                all of level 22: what it loads, its objects, bananas, zones
  tools/data_levels.py --picture 22 [--x 0 --width 64] [--objects]    its map with tiles and colours -> build/assets/maps/level_022.png

What a level loads is read from the code of its loading routine (table $B9801E): the numbers that are loaded just before each call of the loader's routines.
Pictures are parts of the game: build/ only."""
import argparse, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *
import data_maps, data_tiles

LEVELS = 230                                                    # entries of the tables; 0 is no level
LOADERS, EFFECTS, SONGS = 0xB9801E, 0xB981EA, 0xB983B6          # three tables of routines by level
FLAGS, STARTS, PARENT, PERCENT = 0x81D102, 0xBCBF20, 0xBCBACA, 0xBCC2B8
ZONES, OBJECT_LISTS = 0xBC8000, 0xBD8000
BANANA_LIST, BANANA_LISTS, BANANA_PICTURES = 0xB8B549, 0xB8C20D, 0xB8C20B
SIGN_ROOMS = 0xB990C6
CLEAR_BYTE = 0xB999D7                                           # $B999CA fills $800 bytes of VRAM with this byte of its own code (docs/loader.md)
LIGHTS, LIGHT_BYTES = (0x819BC9, 0x81ABD1, 0x81B3D5, 0x81BBD9, 0x81C3DD), 0x804    # a lamp's light: two HDMA tables of 205 entries (1 line, colour number twice, colour) and an end byte
ROUTINES = {0xB9A4DC: "registers", 0x818C66: "map", 0xB9A924: "tiles", 0xB9906B: "common tiles", 0xB999F1: "palettes", 0xB999CA: "clear", 0xB8982F: "unpack", 0xB99036: "song", 0xB99049: "song"}
_insns = None


def insns():
    global _insns
    if _insns is None: _insns = {at: size for at, size, *_ in json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"]}
    return _insns


def follow(entry):
    """The calls of the loader's routines that the code from `entry` on makes, with the numbers that were loaded into A, X, Y before: [(what, a, x, y, address of the call)].
    Reads the instructions one after the other, goes into routines of bank $B9 and comes back; a conditional branch is not taken (so what depends on a condition is seen for one side only)."""
    code, out, reg = insns(), [], {"a": None, "x": None, "y": None}

    def run(pc, depth):
        for _ in range(4000):
            size = code.get(off(pc))
            if size is None: return
            op = b(pc)
            if op in (0xA9, 0xA2, 0xA0): reg[{0xA9: "a", 0xA2: "x", 0xA0: "y"}[op]] = w(pc + 1) if size == 3 else b(pc + 1)
            # colours that the routine writes itself (the six rooms in negative): the whole accumulator is kept for `xba`
            if op == 0xA9: reg["a16"] = w(pc + 1) if size == 3 else (reg.get("a16", 0) & 0xFF00) | b(pc + 1)
            elif op == 0xEB: reg["a16"] = (reg.get("a16", 0) >> 8 | reg.get("a16", 0) << 8) & 0xFFFF
            elif op == 0x9C and w(pc + 1) == 0x2121: reg["colour"] = 0
            elif op == 0x8D and w(pc + 1) == 0x2121: reg["colour"] = 2 * (reg.get("a16", 0) & 0xFF)
            elif op == 0x8D and w(pc + 1) == 0x2122 and reg.get("colour") is not None:
                if b(pc - 6) == 0xBF and take(pc - 2, 2) == bytes([0x49, 0xFF]) and b(pc + 3) == 0xE8 and b(pc + 4) == 0xE0 and b(pc + 7) == 0xD0:      # lda long,x / eor #$FF / sta / inx / cpx # / bne
                    out.append(("inverted colours", l(pc - 5), w(pc + 5), reg["colour"], pc)); reg["colour"] += w(pc + 5)
                else: out.append(("colour byte", reg.get("a16", 0) & 0xFF, None, reg["colour"], pc)); reg["colour"] += 1
            elif op == 0x8D and w(pc + 1) == 0x2116: reg["vram"] = reg["a"]
            elif op == 0x8D and w(pc + 1) == 0x2118 and take(pc + 3, 3) == bytes([0xCA, 0xD0, 0xFA]) and size == 3 and reg["a"] is not None:
                out.append(("fill", reg["a"], reg["x"], reg.get("vram"), pc))            # a loop of the routine itself: X words of A to VRAM from the address written before
            elif op in (0x20, 0x22, 0x4C, 0x5C):
                target = l(pc + 1) if op in (0x22, 0x5C) else (pc & 0xFF0000) | w(pc + 1)
                if target in ROUTINES: out.append((ROUTINES[target], reg["a"], reg["x"], reg["y"], pc))
                elif target >> 16 == 0xB9 and depth < 8:
                    if op in (0x4C, 0x5C): pc = target; continue
                    run(target, depth + 1)
                if op in (0x4C, 0x5C): return
            elif op in (0x60, 0x6B, 0x40): return
            elif op == 0x80: pc += 2 + sb(pc + 1); continue
            pc += size
    run(entry, 0)
    return out


class Level:
    def __init__(self, n):
        self.n = n
        self.flags, self.parent = w(FLAGS + 2 * n), b(PARENT + n)
        self.start = (w(STARTS + 4 * n), w(STARTS + 4 * n + 2))
        self.loader, self.effects, self.song_routine = (0xB90000 | w(t + 2 * n) for t in (LOADERS, EFFECTS, SONGS))
        self.calls = follow(self.loader)
        first = lambda what: next((c[1] for c in self.calls if c[0] == what), None)
        self.registers, self.map = first("registers"), first("map")
        self.song = next((c[1] for c in follow(self.song_routine) if c[0] == "song"), None)
        self.unpacks_single = any(c[0] == "unpack" for c in self.calls)
        self.tile_sets, self.steps = [], []                     # steps: what reaches VRAM, in order: a set of tiles, or ("fill", VRAM word address, word, how many)
        for c in self.calls:
            if c[0] == "tiles": self.tile_sets.append(c[1]); self.steps.append(c[1])
            if c[0] == "common tiles": self.tile_sets += self.common_tiles(); self.steps += self.common_tiles()
            if c[0] == "fill": self.steps.append(("fill", c[3], c[1], c[2]))
            if c[0] == "clear": self.steps.append(("fill", c[1], b(CLEAR_BYTE) * 0x101, 0x400))
        self.palettes = [(0xB90000 | c[1], c[2], c[3]) for c in self.calls if c[0] == "palettes" and c[1]]

    def common_tiles(self):
        """$B9906B: the sign of a bonus room, numbers and letters. Set 6 is loaded besides when the level is entered again after a bonus room (not here)"""
        sign = 0x15
        if self.flags & 0x0400:
            sign = 0x19
            for i in range(3):
                if w(SIGN_ROOMS + 2 * i) == self.n: sign = 0x16 + i
        return [sign, 0x04, 0x14]

    def vram(self): return data_tiles.vram_of(self.steps, single=self.unpacks_single)

    def filled(self):
        """the bytes of VRAM that the routine fills itself, after its sets of tiles"""
        return {(2 * to + i) & 0xFFFF for s in self.steps if not isinstance(s, int) for _, to, word, count in [s] for i in range(2 * count)}

    def cgram_bytes(self):
        """-> the 512 bytes of the colours as the routine leaves them, and the set of bytes it has written"""
        out, sent = bytearray(512), set()
        def put(i, v): out[i & 511] = v; sent.add(i & 511)
        for c in self.calls:
            if c[0] == "palettes" and c[1]:
                for i in range(8 * c[2]): put(2 * c[3] + i, b((0xB90000 | c[1]) + i))
            elif c[0] == "inverted colours":
                for i in range(c[2]): put(c[3] + i, b(c[1] + i) ^ 0xFF)
            elif c[0] == "colour byte": put(c[3], c[1])
        return out, sent

    def cgram(self):
        """256 colours (15 bits)"""
        out = self.cgram_bytes()[0]
        return [(out[2 * i] | out[2 * i + 1] << 8) & 0x7FFF for i in range(256)]

    def zones(self):
        """the camera's zones: (x from, lowest y, highest y, flag); and the two words before the list"""
        a, out = 0xBC0000 | w(ZONES + 2 * self.n), []
        head = (w(a - 4), w(a - 2))
        while w(a) != 0xFFFF: out.append(tuple(w(a + 2 * i) for i in range(4))); a += 8
        return out, head, a + 2

    def objects(self):
        """the level's list: [(kind, x, y, word)], 8 bytes each, kind 0 ends; and the address behind it"""
        return object_list(0xBD0000 | w(OBJECT_LISTS + 2 * self.n))

    def bananas(self):
        """[(kind, picture offset, x, y)]: groups of bananas; a picture is a pattern of bits (banana_picture)"""
        a, out = BANANA_LISTS + w(BANANA_LISTS + 2 * b(BANANA_LIST + self.n)), []
        while w(a):
            out.append((w(a) & 1, w(a) >> 1 & 0x1FF, (w(a + 2) & 0xFFE0) // 4, (w(a + 1) & 0x1FFC) * 2)); a += 4
        return out, a + 2


def object_list(a):
    out = []
    while w(a) & 0xFF or not out and w(a):
        out.append((w(a), w(a + 2), w(a + 4), w(a + 6))); a += 8
        if len(out) > 400: break
    return out, a + (8 if not any(take(a, 8)) else 2)           # the end is a whole entry of zeros (in all lists but a few, whose end is cut short by what follows)


def banana_picture(offset):
    """-> columns, rows, bytes of the pattern (bits column by column)"""
    a = 0xB80000 | (w(BANANA_PICTURES) + offset)
    return b(a), b(a + 1), 2 + (b(a) * b(a + 1) + 7) // 8


def claims(c):
    for a, n, name in ((FLAGS, 2, "flags"), (STARTS, 4, "start"), (ZONES, 2, "zones"), (BANANA_LIST, 1, "bananas")):
        c.add(a, n * LEVELS, "table", "levels/by_level_" + name, "docs/loader.md, docs/levels.md, docs/ground.md")
    c.add(OBJECT_LISTS, 2 * LEVELS, "table", "levels/by_level_objects", "docs/objects.md ($BDF8C4)")
    c.add(PARENT, 256, "table", "levels/by_level_parent", "docs/loader.md"); c.add(PERCENT, 256, "table", "levels/by_level_percent", "docs/loader.md")
    c.add(SIGN_ROOMS, 6, "table", "levels/rooms_with_a_sign", "docs/loader.md ($B9906B)")
    for table, zones in ((0xB8ACAE, 196), (0xB8B481, 20)):       # the zones of the camera that goes up and down: offsets, one more for the end, then the zones
        c.add(table, w(table + 2 * zones), "camera zones", "levels/zones_up_and_down", "docs/ground.md ($B8A909)")
    for a in LIGHTS: c.add(a, LIGHT_BYTES, "HDMA table of a light", "levels/lights", "docs/ground.md, $819AF2 and $819B78")
    lists, groups = set(), set()
    for n in range(1, LEVELS):
        v = Level.__new__(Level); v.n = n
        zones, _, end = v.zones()
        a = 0xBC0000 | w(ZONES + 2 * n)
        c.add(a - 4, end - a + 4, "camera zones", "levels/zones", "docs/loader.md ($BCB079)")
        lists.add(0xBD0000 | w(OBJECT_LISTS + 2 * n))
        bananas, end = v.bananas()
        a = BANANA_LISTS + w(BANANA_LISTS + 2 * b(BANANA_LIST + n))
        c.add(a, end - a, "bananas", "levels/bananas", "docs/ground.md ($B8B6AC)")
        for _, picture, _, _ in bananas:
            c.add(0xB80000 | (w(BANANA_PICTURES) + picture), banana_picture(picture)[2], "banana pattern", "levels/banana_patterns", "docs/ground.md ($B8B6AC)")
    c.add(BANANA_PICTURES, 2, "table", "levels/banana_patterns_at", "docs/ground.md"); c.add(BANANA_LISTS, 2 * (max(b(BANANA_LIST + n) for n in range(LEVELS)) + 1), "table", "levels/banana_lists", "docs/ground.md")
    for a in sorted(lists):
        entries, end = object_list(a)
        c.add(a, end - a, "list of objects", "levels/objects", "docs/objects.md ($BDF8C4)")
        for kind, x, y, word in entries:
            if kind & 0xFF == 5 and (0xBD0000 | word) not in lists | groups:          # a group: a list of its own
                groups.add(0xBD0000 | word)
                # its first entry is skipped by the game (8 bytes, zeros in all of them), the entries follow
                c.add(0xBD0000 | word, object_list((0xBD0000 | word) + 8)[1] - (0xBD0000 | word), "list of objects", "levels/object_groups", "docs/objects.md (kind 5): 8 bytes that are skipped, then the entries")
            if kind & 0xFF == 9:                                                       # floors: a table of passages, 8 bytes each, kind 0 ends
                p = 0xBD0000 | word
                while w(p) & 0xFF: p += 8
                c.add(0xBD0000 | word, p + 2 - (0xBD0000 | word), "passages between floors", "levels/object_floors", "docs/objects.md (kind 9)")


# ---- pictures -----------------------------------------------------------------------------------------------------------------------------

def picture(n, x0=0, y0=0, width=64, height=16, path=None, objects=False):
    """the level's map from block x0, y0 on, width x height blocks, drawn with the tiles and colours the level loads"""
    v = Level(n)
    m = data_maps.Map(v.map)
    regs = dict(data_tiles.register_set(v.registers)[0])
    base = (regs.get(0x210B, 0) & 15) * 0x2000                  # where layer 1 has its tiles, in bytes
    vram, colours = v.vram(), [colour(x) for x in v.cgram()]
    width, height = min(width, m.across - x0), min(height, m.down - y0)
    px = [colours[0]] * (width * 32 * height * 32)
    cache = {}
    for by in range(height):
        for bx in range(width):
            for i, t in enumerate(m.tiles(x0 + bx, y0 + by)):
                key = t & 0xDFFF
                if key not in cache:
                    tile = tile4(vram, (base + 32 * (t & 0x3FF)) & 0xFFFF)
                    if t & 0x4000: tile = [tile[r * 8 + 7 - k] for r in range(8) for k in range(8)]
                    if t & 0x8000: tile = [tile[(7 - r) * 8 + k] for r in range(8) for k in range(8)]
                    cache[key] = [colours[(t >> 10 & 7) * 16 + p] if p else None for p in tile]
                for k, p in enumerate(cache[key]):
                    if p: px[(by * 32 + i // 4 * 8 + k // 8) * width * 32 + bx * 32 + i % 4 * 8 + k % 8] = p
    if objects and not m.rows:
        for kind, x, y, word in v.objects()[0]:                 # a mark where each entry of the list is; y counts upwards from the lower edge
            xx, yy = x - x0 * 32, 512 - y - y0 * 32
            for d in range(-3, 4):
                for e in range(-3, 4):
                    if 0 <= xx + d < width * 32 and 0 <= yy + e < height * 32: px[(yy + e) * width * 32 + xx + d] = (255, 0, 255) if abs(d) == 3 or abs(e) == 3 else (255, 255, 0)
    path = path or os.path.join(OUT, "maps/level_%03d.png" % n)
    save_png(path, width * 32, height * 32, px)
    return "level %d: map %d, blocks %d-%d of %d, registers %s, tile sets %s, palettes %s -> %s" % (n, v.map, x0, x0 + width - 1, m.across, v.registers, v.tile_sets, ["%06X" % p[0] for p in v.palettes], path)


def shapes_picture(n, x0=0, width=64, path=None):
    """the ground of a map of columns: for each half block its form as a grey, flags in colour"""
    m = data_maps.Map(n)
    width = min(width, m.across - x0)
    px = [(0, 0, 0)] * (width * 2 * m.down)
    for y in range(m.down):
        for x in range(width):
            v = m.word(x0 + x, y)
            s = m.shape(v & 0x3FFF)
            for h in range(2):
                f = s[1 - h if v & 0x4000 else h]
                px[y * width * 2 + x * 2 + h] = (4 * (f & 63), 255 if f & 0x40 else 4 * (f & 63), 255 if f & 0x80 else 4 * (f & 63))
    path = path or os.path.join(OUT, "maps/shapes_%02d.png" % n)
    save_png(path, width * 2, m.down, px)
    return path


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("level", nargs="?", type=int); ap.add_argument("--picture", type=int); ap.add_argument("--x", type=int, default=0); ap.add_argument("--y", type=int, default=0)
    ap.add_argument("--width", type=int, default=64); ap.add_argument("--height", type=int, default=16); ap.add_argument("--objects", action="store_true"); ap.add_argument("-o")
    a = ap.parse_args()
    if a.picture is not None: print(picture(a.picture, a.x, a.y, a.width, a.height, a.o, a.objects)); return
    for n in [a.level] if a.level else range(1, LEVELS):
        v = Level(n)
        print("level %3d  flags %04X  starts at %04X,%04X  parent %3d  loader $%06X: registers %s, map %s, tile sets %s, palettes %s; song %s; %d objects, %d groups of bananas, %d zones" % (
            n, v.flags, v.start[0], v.start[1], v.parent, v.loader, v.registers, v.map, v.tile_sets, " ".join("%04X*%d@%d" % (p[0] & 0xFFFF, p[1], p[2]) for p in v.palettes), v.song,
            len(v.objects()[0]), len(v.bananas()[0]), len(v.zones()[0])))
        if a.level:
            for c in v.calls: print("   call at $%06X: %s A=%s X=%s Y=%s" % (c[4], c[0], *("%04X" % r if r is not None else "?" for r in c[1:4])))
            for e in v.objects()[0]: print("   object kind %04X at %5d,%5d: %04X" % e)
            for g in v.bananas()[0]: print("   bananas kind %d pattern %03X (%d x %d) at %5d,%5d" % (g[0], g[1], *banana_picture(g[1])[:2], g[2], g[3]))
            for z in v.zones()[0]: print("   zone from x %5d: y %5d to %5d, flag %d" % z)


if __name__ == "__main__":
    main()
