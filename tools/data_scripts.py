#!/usr/bin/env python3
"""Reads the scripts and lists that the dispatch area walks: animations ($BE), scripts that make objects ($B5), sequences of the screens ($BC), the parade's records and
scripts ($81), the lists of bank $B6. docs/formats.md, docs/dispatch.md

  tools/data_scripts.py                  how many bytes of each kind
  tools/data_scripts.py --animation 1    the steps of animation 1
  tools/data_scripts.py --object B5856D  the script that makes an object, at that address

The walkers themselves are those of tools/find_entries.py (area dispatch): they are run here, and what they mark as data is what this reader claims."""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *

NAMES = {"table of the animation scripts": ("table", "scripts/animations_at"), "animation script": ("animation script", "scripts/animations"),
         "script that makes objects": ("script that makes objects", "scripts/objects"), "table of the levels' set-up": ("table of routines", "code/tables_bank_BF"),
         "table of the levels' lists": ("table", "levels/by_level_objects"), "list of a level": ("list of objects", "levels/objects"),
         "table of the sequences": ("table", "scripts/sequences_at"), "sequence": ("sequence of a screen", "scripts/sequences"),
         "records of bank $81": ("records of the parade", "scripts/parade_records"), "script of bank $81": ("script of the parade", "scripts/parade"),
         "list of bank $B6": ("list of bank $B6", "scripts/lists_B6")}
_marks = None


def marks():
    """{ROM offset: kind} as tools/find_entries.py's walkers leave it"""
    global _marks
    if _marks is None:
        import find_entries as fe
        fe.animations(); fe.spawn_scripts(); fe.level_lists(); fe.sequences(); fe.frame_routines(); fe.cast_scripts(); fe.boss_lists()
        _marks = dict(fe.data)
    return _marks


def claims(c):
    m = marks()
    at = sorted(m)
    k = 0
    while k < len(at):
        e = k
        while e + 1 < len(at) and at[e + 1] == at[e] + 1 and m[at[e + 1]] == m[at[k]]: e += 1
        kind, name = NAMES.get(m[at[k]], (m[at[k]], "scripts/other"))
        c.add(at[k], at[e] - at[k] + 1, kind, name, "tools/find_entries.py, docs/dispatch.md")
        k = e + 1
    for a, n in sorted(script_tiles().items()): c.add(a, n, "tiles of an object", "scripts/tiles_%02X" % (cpu(off(a)) >> 16), "command $94 of a script that makes objects ($B5833B)")


def script_tiles():
    """tiles that a script names for its object (command $94: type, address, bank, how many tiles; $B5833B queues them for VRAM): {address: bytes}"""
    import find_entries as fe
    m, out = marks(), {}
    a = fe.SPAWN_FIRST
    while m.get(off(a)) == "script that makes objects" or m.get(a) == "script that makes objects":
        v = w(a)
        if v < 0x8000: a += 4; continue
        c = v >> 8
        if c == 0x94: out[b(a + 6) << 16 | w(a + 4)] = max(out.get(b(a + 6) << 16 | w(a + 4), 0), 32 * b(a + 7))
        a += fe.SPAWN_LEN[c] or 2
        while w(a) == 0 and a < 0xB5FFF0 and not (m.get(off(a)) or m.get(a)): a += 2
    return out


def animation(n):
    """the steps of an animation from its start to the first step that does not go on: [(address, text)]"""
    import find_entries as fe
    a, out = 0xBE0000 | w(fe.ANIM_TABLE + 2 * n), []
    for _ in range(500):
        c = b(a)
        if c < 0x80: out.append((a, "picture $%04X for %d frames" % (w(a + 1), c))); a += 3; continue
        size = fe.ANIM_LEN.get(c)
        if size is None: out.append((a, "unknown %02X" % c)); break
        out.append((a, "command $%02X %s" % (c, take(a + 1, size - 1).hex())))
        if c in (0x80, 0x82, 0x91) or c == 0x83 and (0xBE0000 | w(a + 1)) == fe.ANIM_STAY: break
        a += size
    return out


def object_script(a):
    """[(address, text)]: fields that are set and commands, to the end"""
    import find_entries as fe
    out = []
    for _ in range(200):
        v = w(a)
        if v < 0x8000: out.append((a, "field $%04X = $%04X" % (v, w(a + 2)))); a += 4; continue
        size = fe.SPAWN_LEN.get(v >> 8)
        if size is None: out.append((a, "unknown %04X" % v)); break
        out.append((a, "command $%02X %s" % (v >> 8, take(a + 2, max(size - 2, 0)).hex())))
        if not size: break
        a += size
    return out


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--animation", type=lambda x: int(x, 0)); ap.add_argument("--object")
    a = ap.parse_args()
    if a.animation is not None:
        for at, text in animation(a.animation): print("$%06X  %s" % (at, text))
    elif a.object:
        for at, text in object_script(int(a.object, 16)): print("$%06X  %s" % (at, text))
    else:
        n = {}
        for kind in marks().values(): n[kind] = n.get(kind, 0) + 1
        for kind, v in sorted(n.items(), key=lambda t: -t[1]): print("%7d  %s" % (v, kind))


if __name__ == "__main__":
    main()
