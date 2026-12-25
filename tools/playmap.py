#!/usr/bin/env python3
"""What a level's list puts where, read from the ROM (docs/objects.md "The level's list", docs/dispatch.md "Scripts that make objects"): for tools/play.py,
which wants to know where the ways out are.

  tools/playmap.py 22 [--all]        the ways out of level 22 (--all: every entry)

An entry of the list $BD8000 + 2n has 8 bytes: kind, x, y, a word. For most kinds the word is a script in bank $B5 that fills the new object's fields; the type
is the value it gives to ObjType ($0D45). Kind 5: the word is a list of its own in $BD, whose first entry is skipped. Nothing is kept in a file."""
import os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "baserom/game.sfc"), "rb").read()
SIZE = {0x81: 4, 0x82: 4, 0x86: 4, 0x88: 4, 0x8D: 4, 0x8E: 4, 0x91: 4, 0x96: 4, 0x97: 4, 0x8F: 6, 0x90: 6, 0x92: 6, 0x94: 8, 0x95: 4}


def w(bank, a): o = (bank & 0x3F) << 16 | a; return ROM[o] | ROM[o + 1] << 8


def script(a, depth=0):
    """the fields a script of bank $B5 writes: {address: value}"""
    f = {}
    for _ in range(200):
        v = w(0xB5, a)
        if v < 0x8000: f[v] = w(0xB5, a + 2); a += 4; continue
        c = v >> 8
        if c in (0x80, 0x83): break
        if c == 0x82 and depth < 4: f = {**script(w(0xB5, a + 2), depth + 1), **f}
        a += SIZE.get(c, 2)
    return f


def entries(level):
    """[(kind, x, y, word, fields)] of a level's list, groups opened"""
    out = []

    def walk(a, skip):
        for i in range(400):
            kind, x, y, word = (w(0xBD, a + 8 * i + k) for k in (0, 2, 4, 6))
            if kind == 0 or kind > 16: break
            if i < skip: continue
            if kind == 5: walk(word, 1); continue
            out.append((kind, x, y, word, script(word) if word >= 0x8000 and kind not in (8, 9, 10) else {}))
    walk(w(0xBD, 0x8000 + 2 * level), 0)
    return out


def exits(level):
    """[(x, y, type, where it leads)]: type $6A (the last entry of most levels: seen, the level is won a little to the right of it), types $11-$13 (ObjOwn1 = the
    level that follows), type $6B (in the levels under water, which have no $6A; probably their end) and barrels that shoot out (type $38, ObjOwn3 bit $80)"""
    r = []
    for kind, x, y, word, f in entries(level):
        t = f.get(0x0D45)
        if t in (0x11, 0x12, 0x13, 0x6A, 0x6B): r.append((x, y, t, f.get(0x1375, 0)))
        elif t == 0x38 and f.get(0x145D, 0) & 0x80: r.append((x, y, t, f.get(0x1561, 0)))
    return r


if __name__ == "__main__":
    n = int(sys.argv[1], 0)
    if "--all" in sys.argv:
        for kind, x, y, word, f in entries(n): print("kind %2d x %04X y %04X word %04X type %s" % (kind, x, y, word, "%02X" % f[0x0D45] if 0x0D45 in f else "-"))
    for x, y, t, to in exits(n): print("way out: x %04X y %04X type %02X leads to %04X" % (x, y, t, to))
