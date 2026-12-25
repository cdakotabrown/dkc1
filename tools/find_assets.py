#!/usr/bin/env python3
"""An account of all 4 MiB of the cartridge: what each stretch is, and where that knowledge comes from. Writes cfg/assets.txt.

  tools/find_assets.py             writes cfg/assets.txt and prints how many bytes there are of each kind
  tools/find_assets.py --holes N   lists the stretches of N bytes and more that no format explains, with who read them

Sources, in this order (a byte belongs to the first that has it):
  1. build/disasm.json: instructions seen running or only inferred (`make disasm`), and the tables of routines of cfg/jump_tables.txt
  2. the readers tools/data_*.py: each says which stretches it can read (its function claims). Formats: docs/formats.md
  3. build/assets/romwatch.bin (tools/data_watch.py: the PC program, parity mode, notes each read of ROM and the instruction that did it) and the data bit of
     build/game.cdl (Mesen2): read by a play, format not known
  4. zeros; the rest was never read by anything

cfg/assets.txt holds addresses, sizes, kinds and names; no byte of the ROM. Two runs on the same sources give the same file. The numbers: docs/assets.md."""
import argparse, bisect, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *
import data_levels, data_maps, data_scripts, data_screens, data_sound, data_sprites, data_texts, data_tiles, data_watch

READERS = [data_sound, data_sprites, data_maps, data_levels, data_scripts, data_texts, data_tiles, data_screens]      # the order decides who keeps a byte that two of them claim
HOLE = 16                # unread bytes between read ones that stay with the table around them (counted apart)
ZEROS = 16               # so many zeros in a row that nobody read are "zeros", fewer are "never read"
HEADER = (0x00FFB0, 0x50, "header", "cartridge/header_and_vectors", "the console's fixed format, docs/ROM.md")
PLAIN = ("tiles", "tiles or tile map of a screen", "sent with a picture, not shown", "tiles of mode 7")
CODE_SEEN, CODE_INFERRED = "code seen running", "code inferred"
ORPHAN = "sprite picture no table names"
READ, UNREAD_INSIDE, ZERO, NEVER = "read, format unknown", "not read, inside a read table", "zeros", "never read"
FILLED, CODE_LIKE, GOES_ON = "filled with $FF", "never read: reads as code", "never read: behind a table that is read"
UNUSED = "unused: "         # a kind that begins so: nothing reads it, and somebody looked at what it is (the readers' claims of that kind, and LOOKED_AT)

# Stretches that no play read and no table names, looked at one by one: (address, bytes, kind, name, what was seen). Only what is still free of it is taken.
LOOKED_AT = [
    (0x81A3CF, 0x802, UNUSED + "HDMA table of a light", "levels/light_nobody_uses", "the second of six tables in a row ($81A3CD, $804 bytes each), in the format of the five that $819AF2 and $819B78 name (entries begin with 1, end bytes 0); its first two bytes are read behind the end of the first"),
    (0x82FD00, 177, UNUSED + "list of addresses", "unknown/addresses_bank_82", "59 addresses of 3 bytes between zeros, the first in bank $81; 3 of them are beginnings of instructions. Probably left by the makers' tools"),
    (0xEF83EA, 25216, UNUSED + "tiles of 8 bits a pixel", "screens/picture_nobody_loads", "on the 64-byte grid of the title's tiles ($EF0700) and inside the length that set 17 of tiles names; drawn so, parts of a picture show (a Kong's face, a butterfly)"),
    (0xE9DCDC, 64, UNUSED + "letters", "screens/letters_nobody_loads", "four more letters behind the 96 that are loaded (2 bits a pixel)"),
    (0xE9DD2D, 1583, UNUSED + "letters", "screens/letters_nobody_loads", "a second set of letters, 2 bits a pixel, drawn and looked at: marks, digits, capitals, small letters"),
    (0x80FE51, 351, CODE_LIKE, "code/not_in_the_listing_bank_80", "disassembled by hand: small routines with rts (a division by $4204, writes of two tiles to VRAM); begins inside an instruction"),
    (0xB89B93, 611, CODE_LIKE, "code/not_in_the_listing_bank_B8", "disassembled by hand: instructions from the first byte on, calls $B89F9A, which the listing does not have either"),
    (0xBCACA2, 942, CODE_LIKE, "code/not_in_the_listing_bank_BC", "disassembled by hand: a routine that asks the bits of the pads ($0502, $0506) one by one and calls a routine of its own for each; probably a tool of the makers"),
    (0xBFAE37, 330, CODE_LIKE, "code/not_in_the_listing_bank_BF", "disassembled by hand: instructions on an object's fields, calls $BFAFE4 and $BFACE7"),
    (0xB6FDB0, 412, CODE_LIKE, "code/not_in_the_listing_bank_B6", "disassembled by hand: instructions from the second byte on (cmp #$0063), returns; docs/enemies2.md: no caller found"),
    (0xCA7701, 2303, UNUSED + "tiles", "screens/map_11_tiles_nobody_sends", "drawn with 4 bits a pixel: goes on as the tiles before it, which picture 11 of the map sends without showing them; behind the $7000 bytes that are sent"),
    (0xE81480, 0xE87A4A - 0xE81480, UNUSED + "tiles", "screens/tiles_nobody_sends_bank_E8", "probably: drawn from $E80EC0 on the grid of 64 bytes (8 bits a pixel) the first part shows smoothly shaded surfaces, drawn with 4 bits a pixel the later part shows pieces of a leafy texture on the grid of 8 x 8; no pointer to it, no copy elsewhere. The choice of language sends its first $5C0 bytes ($E80EC0-$E8147F) along with its letters"),
    (0xCC0010, 1584, UNUSED + "letters", "screens/letters_nobody_loads_bank_CC", "drawn with 2 bits a pixel from $CC0000 (the first is the space): a third set of 100 letters of 16 bytes with shadows, with accented ones; no pointer to it"),
    (0xEFE67E, 3212, UNUSED + "copy of sprite pictures", "sprites/second_copy_bank_EF", "byte for byte the 3212 bytes at $EF775E (five pictures of sprites with the zeros between them); only the first copy is named by the table"),
    (0xB8DEB7, 6084, UNUSED + "copy of the bananas' lists", "levels/bananas_second_copy", "the 4796 bytes from $B8CBFA on once more, then the last 521 and the last 762 bytes before $B8DEB7 once more (5 bytes between differ): what was left in the makers' buffer; no table names it"),
    (0xB9E145, 480, UNUSED + "palettes", "palettes/nobody_loads", "probably: 90 % of it is found in pieces of 16 bytes and more in palettes that are loaded ($B9B723 and others)"),
    (0xBEEF57, 355, UNUSED + "animation script", "scripts/animations_second_copy", "probably an older copy: 322 of its bytes are found in animation scripts (222 at $BEC222)"),
    (0xD4E752, 1024, UNUSED + "tile map", "tiles/tile_map_nobody_loads", "words with a high byte below $20, between the two blocks of set 14; probably a piece of tile map"),
    (0xE5F43B, 2943, UNUSED + "tile map", "screens/tile_map_nobody_loads", "words with a high byte below $20, behind the piece that $80E9F6 sends; probably a tile map"),
]


def code_like(at, n, starts):
    """Does a stretch read as instructions? -> (offset of the first, bytes of instructions, calls and jumps to instructions of the listing, returns) or None.
    Tried from its first four bytes on, with 16 and 8 bits; no brk, cop, stp, wdm; no call or jump to a place that is not an instruction; at least one return or one call into the listing."""
    import disasm as D
    best = None
    for skip in range(0, min(4, n)):
        for m8, x8 in ((False, False), (True, False), (True, True)):
            o, calls, rets, same = at + skip, 0, 0, 0
            while o < at + n:
                try: i = D.decode(ROM, o, m8, x8)
                except Exception: break
                if i.name in ("brk", "cop", "stp", "wdm") or o + i.size > at + n: break
                t = D.branch_target(i)
                if t is not None and i.name in ("jsr", "jsl", "jmp", "jml") and i.mode in ("abs", "long"):
                    if off(t) in starts: calls += 1
                    elif not at <= off(t) < at + n: break
                if i.name == "rep": m8, x8 = m8 and not i.operand & 0x20, x8 and not i.operand & 0x10
                if i.name == "sep": m8, x8 = m8 or bool(i.operand & 0x20), x8 or bool(i.operand & 0x10)
                if i.name in ("rts", "rtl", "rti"): rets += 1
                same += ROM[o] == ROM[at + skip]
                o += i.size
            got = o - at - skip
            cand = (got >= 0.9 * (n - skip) and same < got // 2, calls + rets, got, skip, calls, rets)
            if best is None or cand > best: best = cand
    return (best[3], best[2], best[4], best[5]) if best and best[0] and (best[4] or best[5]) and best[2] >= 6 else None


def stretches(flags):
    """[(from, to)] of the runs where flags is true (a bytes object of 0 and 1)"""
    out, at = [], 0
    while True:
        at = flags.find(1, at)
        if at < 0: return out
        end = flags.find(0, at)
        if end < 0: end = len(flags)
        out.append((at, end)); at = end


def account():
    """-> entries [(offset, bytes, kind, name, source)] that cover the ROM once, overlaps [(offset, bytes, who has it, who wanted it too)], notes"""
    dis = json.load(open(os.path.join(game.ROOT, "build/disasm.json")))
    owner = [None] * SIZE
    entries, overlaps = [], []

    def put(at, n, kind, name, source):
        """gives the bytes that are still free to a new entry; what is taken already is an overlap, unless both are the same kind and name"""
        at2 = at
        while at2 < at + n:
            free = owner[at2] is None
            end = at2
            while end < at + n and (owner[end] is None) == free and (free or owner[end] == owner[at2]): end += 1
            if free:
                owner[at2:end] = [len(entries)] * (end - at2)
                entries.append((at2, end - at2, kind, name, source))
            elif entries[owner[at2]][2:4] != (kind, name) and not (kind == "palette" == entries[owner[at2]][2]): overlaps.append((at2, end - at2, entries[owner[at2]][2:4], (kind, name)))
            at2 = end

    code = bytearray(SIZE)
    for at, size, _, _, inferred in dis["insns"]: code[at:at + size] = bytes([2 if inferred else 1]) * size
    for flag, kind in ((1, CODE_SEEN), (2, CODE_INFERRED)):
        for x, y in stretches(bytes(1 if v == flag else 0 for v in code)):
            for p in range(x >> 16, (y - 1 >> 16) + 1): put(max(x, p << 16), min(y, p + 1 << 16) - max(x, p << 16), kind, "code/bank_%02X" % (cpu(max(x, p << 16)) >> 16), "build/disasm.json")
    for line in open(os.path.join(game.ROOT, "cfg/jump_tables.txt")):
        f = line.split(";")[0].split()
        if len(f) < 3 or line.startswith("#"): continue
        at, count, step = off(int(f[0], 16)), int(f[1]), 4 if "step4" in f else 2
        put(at, count * step, "table of routines", "code/tables_bank_%02X" % (cpu(at) >> 16), "cfg/jump_tables.txt, docs/dispatch.md")
    put(*HEADER)
    c = Claims()
    for r in READERS: r.claims(c)
    for at, n, kind, name, source in c.list:
        if at + n > SIZE: sys.exit("%s at %06X runs over the end of the ROM" % (name, at))
        if kind in PLAIN:                                    # sent as it is, often with more bytes than it has: it ends where something else begins
            end = next((i for i in range(at, at + n) if owner[i] is not None and entries[owner[i]][2:4] != (kind, name)), at + n)
            if end < at + n: overlaps.append((end, at + n - end, entries[owner[end]][2:4], (kind, name)))
            n = end - at
        put(at, n, kind, name, source)

    who, reader, dma, runs = data_watch.load()
    cdl = open(os.path.join(game.DIR, game.CDL), "rb").read()
    labels = sorted((int(k), v) for k, v in dis["labels"].items() if not v.startswith("loc_"))
    keys = [k for k, _ in labels]

    def routine(pc):
        if not pc: return "Mesen2's log only"
        i = bisect.bisect_right(keys, off(pc)) - 1
        return labels[i][1] if i >= 0 and labels[i][0] >> 16 == off(pc) >> 16 else "$%06X" % pc
    free = bytes(1 if o is None else 0 for o in owner)
    read = bytes(1 if free[i] and (who[i] or cdl[i] & 2) else 0 for i in range(SIZE))
    # a read stretch, with holes of a few unread bytes, as long as bank, reading routine and way of reading stay the same
    runs_read = stretches(read)
    groups = []
    for x, y in runs_read:
        key = (x >> 16, routine(reader[x]), who[x])
        if groups and groups[-1][2] == key and x - groups[-1][1] <= HOLE and all(free[groups[-1][1]:x]): groups[-1][1] = y
        else: groups.append([x, y, key])
    by = {1: "the CPU", 2: "DMA", 3: "the CPU and DMA", 4: "HDMA", 5: "the CPU and HDMA", 6: "DMA and HDMA", 7: "the CPU, DMA and HDMA", 0: "the CPU (Mesen2)"}
    for x, y, (bank, name, w_) in groups:
        for p, q in stretches(read[x:y]): put(x + p, q - p, READ, "unknown/bank_%02X" % (cpu(x) >> 16), "read by %s in %s" % (by[w_], name))
        for p, q in stretches(bytes(1 - v for v in read[x:y])): put(x + p, q - p, UNREAD_INSIDE, "unknown/bank_%02X" % (cpu(x) >> 16), "between bytes that %s reads" % name)
    for at, n, kind, name, source in LOOKED_AT:
        if any(owner[i] is not None for i in range(off(at), off(at) + n)): sys.exit("looked at: $%06X is taken by a reader or was read by a play; look again" % at)
        put(off(at), n, kind, name, "looked at: " + source)
    starts = {at for at, *_ in dis["insns"]}
    for x, y in stretches(bytes(1 if o is None else 0 for o in owner)):
        for p in range(x >> 16, (y - 1 >> 16) + 1):
            lo, hi = max(x, p << 16), min(y, p + 1 << 16)
            # pictures of sprites that the table $BBCC9C does not name: two or more in a row at the start of a stretch nobody read, or one that fills it
            found = data_sprites.chain(lo, hi)
            if len(found) >= 2 or (found and not any(ROM[found[-1][0] + found[-1][1]:hi])):
                for at, n in found: put(at, n, ORPHAN, "sprites/not_in_the_table_bank_%02X" % (cpu(lo) >> 16), "reads as a picture of sprites; no entry of $BBCC9C names it, no play read it")
                lo = found[-1][0] + found[-1][1]
            zero = bytes(1 if v == 0 else 0 for v in ROM[lo:hi])
            for s, e in stretches(zero):
                if e - s >= ZEROS: put(lo + s, e - s, ZERO, "-", "nothing reads them")
            for s, e in stretches(bytes(1 if owner[i] is None else 0 for i in range(lo, hi))):
                at, n, bank = lo + s, e - s, "unknown/bank_%02X" % (cpu(lo) >> 16)
                before = entries[owner[at - 1]] if at & 0xFFFF and owner[at - 1] is not None else None
                code = code_like(at, n, starts) if n >= 6 else None
                if not any(ROM[at:at + n]): put(at, n, ZERO, "-", "nothing reads them")              # fewer than 16, but nothing else in the gap
                elif n >= 4 and ROM[at:at + n] == b"\xFF" * n: put(at, n, FILLED, "-", "nothing reads them")
                elif at >> 16 == 0x3D and n >= 16 and any(data_levels.object_list(at + h)[0] and at + n - 8 <= data_levels.object_list(at + h)[1] <= at + n for h in (0, 8) if not any(ROM[at:at + h])):
                    put(at, n, UNUSED + "list of objects", "levels/objects_nobody_names", "reads as a group of objects (8 bytes 0, entries of 8 bytes, the end) or as a list; no entry of kind 5 and no level names it")
                elif code: put(at, n, CODE_LIKE, "code/not_in_the_listing_bank_%02X" % (cpu(lo) >> 16), "from +%d on %d bytes read as instructions, %d calls into the listing, %d returns; no play ran it, the listing does not have it" % code)
                elif before and before[2] in (READ, UNREAD_INSIDE): put(at, n, GOES_ON, bank, "follows what was %s" % before[4].replace("between bytes that ", "read by ").replace(" reads", ""))
                else: put(at, n, NEVER, bank, "no play read it, no format names it")
    if any(o is None for o in owner): sys.exit("bytes without an entry")
    entries.sort()
    return entries, overlaps, runs


def write(entries, overlaps, runs, path):
    lines = []
    for at, n, kind, name, source in entries:                # neighbours of one kind, name and source share a line
        if lines and lines[-1][0] + lines[-1][1] == at and lines[-1][2:5] == [kind, name, source] and at & 0xFFFF: lines[-1][1] += n; lines[-1][5] += 1
        else: lines.append([at, n, kind, name, source, 1])
    with open(path, "w") as f:
        f.write("# An account of the cartridge's 4,194,304 bytes. Written by tools/find_assets.py: do not edit. Addresses, sizes, kinds and names; no contents.\n"
                "# address, bytes (decimal), kind, name ; where the knowledge comes from. Kinds and numbers: docs/assets.md; formats: docs/formats.md.\n"
                "# Reads of the ROM were noted in %d plays (tools/data_watch.py).\n\n" % len(runs))
        for at, n, kind, name, source, pieces in lines:
            f.write("%06X %7d  %-30s  %s ; %s%s\n" % (cpu(at), n, kind.replace(" ", "_").replace(",", ""), name, source, ", %d pieces" % pieces if pieces > 1 else ""))
        f.write("\n# Stretches that two formats claim; the first named keeps them (reasons: docs/assets.md)\n")
        for at, n, has, wanted in sorted(overlaps): f.write("# overlap %06X %6d  %s %s | %s %s\n" % (cpu(at), n, has[0].replace(" ", "_"), has[1], wanted[0].replace(" ", "_"), wanted[1]))
    return len(lines)


GROUPS = [("code seen running", lambda k: k == CODE_SEEN), ("code inferred", lambda k: k == CODE_INFERRED),
          ("data of a known format", lambda k: k not in (CODE_SEEN, CODE_INFERRED, READ, UNREAD_INSIDE, ZERO, NEVER, ORPHAN, FILLED, CODE_LIKE, GOES_ON) and not k.startswith(UNUSED)),
          ("read by a play, format unknown", lambda k: k == READ), ("not read, a few bytes inside such a table", lambda k: k == UNREAD_INSIDE),
          ("zeros, or filled with $FF", lambda k: k in (ZERO, FILLED)), ("never read: pictures of sprites that no table names", lambda k: k == ORPHAN),
          ("never read: looked at, what it is", lambda k: k.startswith(UNUSED)), ("never read: reads as code that the listing does not have", lambda k: k == CODE_LIKE),
          ("never read: behind a table that a play read", lambda k: k == GOES_ON), ("never read by anything, unknown", lambda k: k == NEVER)]


def totals(entries):
    kinds = {}
    for _, n, kind, _, _ in entries: kinds[kind] = kinds.get(kind, 0) + n
    out = []
    for name, test in GROUPS:
        out.append((name, sum(n for k, n in kinds.items() if test(k)), sorted(((k, n) for k, n in kinds.items() if test(k)), key=lambda t: -t[1])))
    return out


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--holes", type=int); ap.add_argument("--out", default=os.path.join(game.ROOT, "cfg/assets.txt"), help="the file to write (default cfg/assets.txt)")
    a = ap.parse_args()
    entries, overlaps, runs = account()
    if a.holes:
        merged = []
        for at, n, kind, name, source in entries:
            if kind not in (READ, UNREAD_INSIDE, NEVER, GOES_ON, CODE_LIKE): continue
            if merged and merged[-1][0] + merged[-1][1] == at and merged[-1][2] == (kind == NEVER) and at & 0xFFFF: merged[-1][1] += n
            else: merged.append([at, n, kind == NEVER, source])
        for at, n, never, source in merged:
            if n >= a.holes: print("%06X-%06X %6d  %s  %s  %s" % (cpu(at), cpu(at + n - 1), n, "never read" if never else "read      ", source, take(at, 12).hex()))
        return
    lines = write(entries, overlaps, runs, a.out)
    print("%s: %d lines, %d overlaps, reads from %d plays" % (os.path.relpath(a.out, game.ROOT), lines, len(overlaps), len(runs)))
    for name, n, parts in totals(entries):
        print("%-52s %8d  %6.2f %%" % (name, n, 100.0 * n / SIZE))
        if name.startswith("data") or "looked at" in name:
            for k, m in parts: print("    %-38s %8d" % (k, m))
    print("%-52s %8d" % ("all", sum(n for _, n, _ in totals(entries))))


if __name__ == "__main__":
    main()
