#!/usr/bin/env python3
"""Unpacks the game's packed tiles. The format: docs/loader.md; made from reading $B89833 and compared with it.

  tools/unpack.py E50000 [-o file]     the block at that address
  tools/unpack.py --set 5              a tile set of $B9A994: every block, where it goes, its size
  tools/unpack.py --sets               all 30 of them
  tools/unpack.py --all [-o folder]    every packed block of the ROM, once
  tools/unpack.py --check calls.txt    compares with what the original left in memory. calls.txt: lines "U <address> <length> <crc32>"
                                       as tools/lua/unpack_probe.lua prints them
Output files are parts of the ROM: only into ignored folders (build/)."""
import argparse, os, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game

SETS, SET_COUNT = 0xB9A994, 30
SINGLE = [0xE73BDE]                                 # $B98D06 unpacks it by itself, before tile set 14 takes it from memory


def unpack(rom, address, limit=0x10000):
    """-> (data, number of packed bytes). `address`: CPU address in banks $C0-$FF (or a mirror)."""
    base = address & 0x3FFFFF
    at, out = base + 0x80, bytearray()              # 64 words first, then the commands
    while len(out) <= limit:
        c = rom[at]
        at += 1
        n = c & 0x3F
        if c == 0: return bytes(out), at - base
        if c < 0x40: out += rom[at:at + n]; at += n
        elif c < 0x80:
            if n == 0: raise ValueError("a run of nothing at %d" % (at - base))
            out += rom[at:at + 1] * n; at += 1
        elif c < 0xC0:
            start = rom[at] | rom[at + 1] << 8      # from the beginning of the output, not back from here
            at += 2
            if n == 0 or start >= len(out): raise ValueError("copy of %d from %d at output %d" % (n, start, len(out)))
            for i in range(n): out.append(out[start + i])
        else: out += rom[base + 2 * n:base + 2 * n + 2]
    raise ValueError("no end")


def tile_set(rom, number):
    """-> [(address, VRAM word address, size in VRAM, packed)]"""
    w = lambda a: rom[a & 0x3FFFFF] | rom[(a & 0x3FFFFF) + 1] << 8
    r = SETS + w(SETS + 2 * number)
    out = []
    while rom[r & 0x3FFFFF]:
        out.append((rom[r & 0x3FFFFF] << 16 | w(r + 1), w(r + 3) & 0x7FFF, w(r + 5), w(r + 3) >> 15))
        r += 7
    return out


def packed_blocks(rom):
    return sorted({a for s in range(SET_COUNT) for a, _, _, p in tile_set(rom, s) if p} | set(SINGLE))


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("address", nargs="?"); ap.add_argument("-o"); ap.add_argument("--set", type=int); ap.add_argument("--sets", action="store_true")
    ap.add_argument("--all", action="store_true"); ap.add_argument("--check")
    a = ap.parse_args()
    rom = open(os.path.join(game.DIR, game.ROM), "rb").read()
    if a.address:
        data, packed = unpack(rom, int(a.address, 16))
        print("$%s: %d bytes from %d, crc %08X" % (a.address.upper(), len(data), packed, zlib.crc32(data)))
        if a.o: open(a.o, "wb").write(data)
    if a.all:
        for addr in packed_blocks(rom):
            data, packed = unpack(rom, addr)
            print("$%06X-$%06X  %5d bytes from %5d" % (addr, addr + packed - 1, len(data), packed))
            if a.o: os.makedirs(a.o, exist_ok=True); open(os.path.join(a.o, "%06X.bin" % addr), "wb").write(data)
    if a.set is not None or a.sets:
        for s in range(SET_COUNT) if a.sets else [a.set]:
            for addr, vram, size, packed in tile_set(rom, s):
                n = "%d bytes from %d" % (lambda d: (len(d[0]), d[1]))(unpack(rom, addr)) if packed else "not packed"
                print("set %2d  $%06X -> VRAM $%04X  %5d bytes  %s" % (s, addr, vram, size, n))
    if a.check:
        seen, bad = {}, 0
        for l in open(a.check):
            f = l.split()
            if len(f) == 4 and f[0] == "U": seen[int(f[1], 16)] = (int(f[2]), int(f[3], 16))
        for addr, (n, crc) in sorted(seen.items()):
            try: data = unpack(rom, addr)[0]
            except (ValueError, IndexError) as e: data = b""; print("  $%06X: %s" % (addr, e))
            if (len(data), zlib.crc32(data)) != (n, crc): bad += 1; print("  $%06X differs: %d bytes, the original has %d" % (addr, len(data), n))
        missing = [x for x in packed_blocks(rom) if x not in seen]
        print("%d different blocks compared, %d differ, %d of the ROM's not seen: %s" % (len(seen), bad, len(missing), " ".join("%06X" % x for x in missing)))
        sys.exit(bad != 0 or not seen)


if __name__ == "__main__":
    main()
