#!/usr/bin/env python3
"""Reads what the picture chip is loaded with: sets of tiles (packed and plain), sets of registers, palettes. docs/formats.md, docs/loader.md

  tools/data_tiles.py                       the 30 sets of tiles, the 23 sets of registers, the palettes that the code names
  tools/data_tiles.py --tiles 1 [--colours B9A1DC]    a set's tiles as the picture chip gets them -> build/assets/tiles/set_01.png
  tools/data_tiles.py --raw EF83EA 25216              any stretch of the ROM as tiles of 4 bits -> build/assets/tiles/raw_EF83EA.png

Pictures are parts of the game: build/ only."""
import argparse, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *
import unpack

TILE_SETS, TILE_SET_COUNT = 0xB9A994, 30
REGISTER_SETS, REGISTER_SET_COUNT = 0xB9A50E, 23
COLOUR_MATHS, LEVELS = 0xB9D7AE, 230
LOAD_PALETTES = 0xB999F1                    # A = address in bank $B9, X = pieces of 8 bytes (4 colours), Y = first colour
UNPACK_BUFFER = 0x7E79FC
SINGLE = 0xE73BDE                           # the packed block that $B98D06 unpacks by itself; tile set 14 then sends it from the buffer


def tile_set(n):
    """-> [(address, VRAM word address, bytes sent, packed)]; an address in bank $7E means the unpack buffer as an earlier block left it"""
    return unpack.tile_set(ROM, n)


def tile_set_end(n):
    r = TILE_SETS + w(TILE_SETS + 2 * n)
    while b(r): r += 7
    return r + 1


def block(address, size, packed):
    """the bytes a block of a set puts into VRAM. A plain block is read by DMA, whose address stays in its bank; of a packed one only what it has (see docs/loader.md: the rest is what the buffer held before)"""
    if packed: return unpack.unpack(ROM, address)[0][:size]
    return bytes(b((address & 0xFF0000) | ((address + i) & 0xFFFF)) for i in range(size))


def vram_of(sets, vram=None, single=False):
    """VRAM (64 KiB) after these sets were loaded in this order; between them there may be fills (data_levels.Level.steps)"""
    vram = vram if vram is not None else bytearray(0x10000)
    buffer = bytearray(0x8000)
    if single:
        d = unpack.unpack(ROM, SINGLE)[0]; buffer[:len(d)] = d
    for s in sets:
        if not isinstance(s, int):                                               # ("fill", VRAM word address, word, how many): a level's routine writes these itself
            _, to, word, count = s
            for i in range(count): vram[(2 * (to + i)) & 0xFFFF], vram[(2 * (to + i) + 1) & 0xFFFF] = word & 0xFF, word >> 8
            continue
        for address, to, size, packed in tile_set(s):
            if address >> 16 == 0x7E: data = bytes(buffer[address - UNPACK_BUFFER:address - UNPACK_BUFFER + size])
            elif packed:
                d = unpack.unpack(ROM, address)[0]; buffer[:len(d)] = d
                data = bytes(buffer[:size])                              # more than the block has: what was in the buffer goes along
            else: data = block(address, size, False)
            for i, x in enumerate(data): vram[(2 * to + i) & 0xFFFF] = x
    return vram


def register_set(n):
    """-> [(register, value)] in the order they are written"""
    at, out = REGISTER_SETS + w(REGISTER_SETS + 2 * n), []
    while w(at):
        reg = w(at); at += 2
        if reg & 0x8000:
            reg &= 0x7FFF
            out.append((reg, b(at))); at += 1; reg += 1
        out.append((reg, b(at))); at += 1
    return out, at + 2


def palette(address, pieces):
    """-> colours (15 bits each), 4 for each piece of 8 bytes"""
    return [w(address + 2 * i) for i in range(4 * pieces)]


def palette_calls():
    """every call of LoadPalettes in the listing with the numbers loaded just before it: [(address in $B9, pieces, first colour, caller)]. A call whose address comes from further away has None there"""
    insns = json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"]
    out = []
    for k, (at, size, *_) in enumerate(insns):
        op = ROM[at]
        if not ((op == 0x22 and l(at + 1) == LOAD_PALETTES) or (op == 0x20 and at >> 16 == 0x39 and w(at + 1) == LOAD_PALETTES & 0xFFFF)): continue
        got = {}
        for at2, size2, *_ in reversed(insns[max(0, k - 8):k]):
            op2 = ROM[at2]
            if op2 in (0x20, 0x22, 0x4C, 0x5C, 0x60, 0x6B, 0x80): break            # another routine in between: the numbers are not from here
            name = {0xA9: "a", 0xA2: "x", 0xA0: "y"}.get(op2)
            if name and name not in got and size2 == 3: got[name] = w(at2 + 1)
        out.append((0xB90000 | got["a"] if "a" in got else None, got.get("x"), got.get("y"), cpu(at)))
    return out


def claims(c):
    src = "docs/loader.md, $B9A924"
    c.add(TILE_SETS, 2 * TILE_SET_COUNT, "table", "tiles/set_offsets", src)
    c.add(TILE_SETS + 2 * TILE_SET_COUNT, max(tile_set_end(n) for n in range(TILE_SET_COUNT)) - TILE_SETS - 2 * TILE_SET_COUNT, "table", "tiles/sets", src)
    packed, plain = {SINGLE: unpack.unpack(ROM, SINGLE)[1]}, {}
    for n in range(TILE_SET_COUNT):
        for address, to, size, is_packed in tile_set(n):
            if address >> 16 == 0x7E: continue
            if is_packed: packed[address] = unpack.unpack(ROM, address)[1]
            else: plain[address] = max(size, plain.get(address, 0))
    for address, size in sorted(packed.items()): c.add(address, size, "packed tiles", "tiles/packed_%06X" % address, "docs/loader.md, $B8982F")
    c.add(REGISTER_SETS, 2 * REGISTER_SET_COUNT, "table", "registers/set_offsets", "docs/loader.md, $B9A4DC")
    end = max(register_set(n)[1] for n in range(REGISTER_SET_COUNT))
    c.add(REGISTER_SETS + 2 * REGISTER_SET_COUNT, end - REGISTER_SETS - 2 * REGISTER_SET_COUNT, "table", "registers/sets", "docs/loader.md, $B9A4DC")
    c.add(COLOUR_MATHS, 4 * LEVELS - 1, "table", "levels/colour_maths", "docs/loader.md, $B9AD17")      # the last entry's fourth byte, which nothing uses, is the first of the tiles behind
    # palettes: the stretches that the calls name, put together where they share bytes
    spans = sorted((address, address + 8 * pieces) for address, pieces, first, caller in palette_calls() + extra_palettes() if address and pieces)
    merged = []
    for x, y in spans:
        if merged and x <= merged[-1][1]: merged[-1][1] = max(merged[-1][1], y)
        else: merged.append([x, y])
    for x, y in merged: c.add(x, min(y, COLOUR_MATHS) - x if x < COLOUR_MATHS else y - x, "palette", "palettes/%06X" % x, "calls of $B999F1 (tools/data_tiles.py lists them)")
    # Plain tiles last, and only what nothing else has: a set often sends more bytes than the block has (docs/loader.md), up into the next block, a song or pictures of sprites.
    # So a block is taken to end where the next thing begins. find_assets.py lists what it would have run into
    starts = sorted(plain)
    for k, address in enumerate(starts):
        size = min(plain[address], 0x10000 - (address & 0xFFFF))                  # a DMA stays in its bank
        if k + 1 < len(starts) and starts[k + 1] >> 16 == address >> 16: size = min(size, starts[k + 1] - address)
        c.add(address, size, "tiles", "tiles/plain_%06X" % address, src)
        over = (address & 0xFFFF) + plain[address] - 0x10000                      # and goes on at the bank's beginning
        if over > 0: c.add(address & 0xFF0000, over, "tiles", "tiles/plain_%06X" % address, src + "; sent behind the bank's end")


def extra_palettes():
    """palettes whose address is not loaded just before the call: those of the levels' loading routines, found by following them (tools/data_levels.py)"""
    import data_levels
    out = set()
    for n in range(1, data_levels.LEVELS):
        for call in data_levels.follow(0xB90000 | w(data_levels.LOADERS + 2 * n)) + data_levels.follow(0xB90000 | w(data_levels.EFFECTS + 2 * n)):
            if call[0] == "palettes" and call[1] and call[2]: out.add((0xB90000 | call[1], call[2], call[3], call[4]))
    return sorted(out)


def tiles_picture(vram, colours, first=0, count=1024, path=None, across=32):
    rows = (count + across - 1) // across
    px = [(0, 0, 0)] * (across * 8 * rows * 8)
    for t in range(count):
        tile = tile4(vram, (first + 32 * t) & 0xFFFF)
        for i, v in enumerate(tile): px[(t // across * 8 + i // 8) * across * 8 + t % across * 8 + i % 8] = colours[v]
    save_png(path, across * 8, rows * 8, px)
    return path


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--tiles", type=int); ap.add_argument("--colours"); ap.add_argument("-o"); ap.add_argument("--raw", nargs=2)
    a = ap.parse_args()
    if a.raw:                                # any stretch of the ROM looked at as tiles: to see what something unknown is
        address, size = int(a.raw[0], 16), int(a.raw[1])
        colours = [colour(x) for x in palette(int(a.colours, 16), 4)] if a.colours else [(17 * i, 17 * i, 17 * i) for i in range(16)]
        print(tiles_picture(take(address, size) + bytes(64), colours, 0, size // 32, a.o or os.path.join(OUT, "tiles/raw_%06X.png" % address)))
        return
    if a.tiles is not None:
        vram = vram_of([a.tiles], single=a.tiles == 14)
        colours = [colour(x) for x in palette(int(a.colours, 16), 4)] if a.colours else [(17 * i, 17 * i, 17 * i) for i in range(16)]
        lo = min(to for _, to, _, _ in tile_set(a.tiles)) * 2
        hi = max(to * 2 + size for _, to, size, _ in tile_set(a.tiles))
        print(tiles_picture(vram, colours, lo, (hi - lo) // 32, a.o or os.path.join(OUT, "tiles/set_%02d.png" % a.tiles)))
        return
    for n in range(TILE_SET_COUNT):
        for address, to, size, packed in tile_set(n):
            more = "packed: %d bytes from %d" % (lambda d: (len(d[0]), d[1]))(unpack.unpack(ROM, address)) if packed else "from the unpack buffer" if address >> 16 == 0x7E else ""
            print("tile set %2d  $%06X -> VRAM $%04X  %5d bytes  %s" % (n, address, to, size, more))
    for n in range(REGISTER_SET_COUNT):
        print("register set %2d  %s" % (n, " ".join("%04X=%02X" % rv for rv in register_set(n)[0])))
    for address, pieces, first, caller in sorted(palette_calls(), key=lambda t: (t[0] or 0, t[3])):
        print("palettes  %s  %s pieces to colour %s, called at $%06X" % ("$%06X" % address if address else "?", pieces, first, caller))


if __name__ == "__main__":
    main()
