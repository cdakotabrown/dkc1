#!/usr/bin/env python3
"""For every level: which map of blocks its loading routine chooses (table $B9801E -> code -> lda #n, jsl $818C66), its look, and which fetch routines its logic routine (table $80C56C) calls.
The claim it checks (the ASSUME(BlocksBank == 0x80) in c/ground_map.c rests on it): maps 5 and 8, the ones in rows with a blocks' bank of their own, go with the routines for maps in rows,
all others with those for columns; and no loading routine calls a fetch routine of the other kind. Read from the ROM and the listing (build/disasm.json), nothing is run.

  tools/mapkind.py            a line for each combination, "0 of 230" twice, and the map of level $68, whose layer is drawn by a routine of its own. Exit code 1 if a level does not fit"""
import json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from disasm import OPS
rom = open(os.path.join(game.DIR, game.ROM), "rb").read()
size = {i[0]: i[1] for i in json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"]}
def walk(start, calls):
    todo, seen, out = [start & 0x3FFFFF], set(), []
    while todo:
        o = todo.pop()
        while o in size and o not in seen:
            seen.add(o); name, mode = OPS[rom[o]][:2]; n = size[o]; v = int.from_bytes(rom[o + 1:o + n], "little")
            out.append((o, name, mode, v))
            if mode == "rel8": todo.append(o + n + ((v ^ 0x80) - 0x80))
            if name in ("jmp", "jsr") and mode == "abs" and (name == "jmp" or calls): todo.append(o & ~0xFFFF | v)
            if name in ("jml", "jsl") and mode == "long" and calls and (v >> 16) == 0xB9: todo.append(v & 0x3FFFFF)
            if name in ("bra", "brl", "jmp", "jml", "rts", "rtl", "rti"): break
            o += n
    return sorted(out)
FETCH = {0x818705: "column", 0x81890E: "row", 0x818B60: "columns", 0x818B6B: "columns2", 0x818CE7: "rows", 0x818CEF: "rows_r", 0x818DFA: "rows_c"}
bad = 0; kinds = {}
for lv in range(230):
    e = 0x390000 | int.from_bytes(rom[0x39801E + 2 * lv:][:2], "little")
    code = walk(e, True)
    maps = set(); looks = set()
    for k, (o, name, mode, v) in enumerate(code):
        if name == "jsl" and v == 0x818C66:
            p = code[k - 1]; assert p[1] == "lda" and p[2].startswith("imm"), hex(o); maps.add(p[3])
        if name in ("sta", "stz") and mode == "dp" and v == 0x32:
            looks.add(0 if name == "stz" else code[k - 1][3])
    logic = int.from_bytes(rom[0x00C56C + 4 * lv + 2:][:2], "little")
    f = sorted({FETCH[v] for o, name, mode, v in walk(logic, False) if name in ("jsl", "jml") and v in FETCH})
    wide = bool(maps & {5, 8})
    ok = len(maps) == 1 and len(looks) == 1 and (f == ["rows"] if wide else f in (["columns"], ["columns2"], [])) and (wide == bool(looks & {3, 9}))
    kinds[(tuple(sorted(maps)), tuple(sorted(looks)), tuple(f))] = kinds.get((tuple(sorted(maps)), tuple(sorted(looks)), tuple(f)), 0) + 1
    if not ok: bad += 1; print("level %d: maps %s looks %s logic $80%04X fetches %s" % (lv, sorted(maps), sorted(looks), logic, f))
for k in sorted(kinds): print("map %s look %s fetch %s: %d levels" % (k + (kinds[k],)))
print("%d of 230 levels do not fit" % bad); misfits = bad
# the loading routines themselves call the fetch routines, too (the far layer is drawn column by column)
bad = 0
for lv in range(230):
    e = 0x390000 | int.from_bytes(rom[0x39801E + 2 * lv:][:2], "little")
    code = walk(e, True)
    maps = {code[k - 1][3] for k, c in enumerate(code) if c[1] == "jsl" and c[3] == 0x818C66}
    f = {FETCH[c[3]] for c in code if c[1] in ("jsl", "jml") and c[3] in FETCH}
    wide = bool(maps & {5, 8})
    if (wide and f - {"rows", "rows_r", "rows_c"}) or (not wide and f - {"column", "row", "columns", "columns2"}): bad += 1; print("loading of level %d: map %s calls %s" % (lv, maps, f))
print("%d of 230 loading routines call a fetch routine of the other kind" % bad)
m = {int.from_bytes(rom[0x39801E + 2 * 0x68:][:2], "little")}
print("level $68 (DrawShip, $809F90 column):", [c[3] for k, c in enumerate(walk(0x390000 | m.pop(), True)) if c[1] == "lda" and walk(0x390000 | int.from_bytes(rom[0x39801E + 2 * 0x68:][:2], "little"), True)[k + 1][3] == 0x818C66])
sys.exit(1 if misfits or bad else 0)
