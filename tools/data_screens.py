#!/usr/bin/env python3
"""Reads what the screens (logos, title, menus, maps, Cranky and the others, endings) send to the picture chip as it is: tiles, tile maps, palettes. docs/formats.md

  tools/data_screens.py                 every call of the copy routine $B999AD / $B999B1 with a source the code names, and the 13 pictures of the map
  tools/data_screens.py --map 0         picture 0 of the map (the island) -> build/assets/screens/map_00.png

None of this is packed: a picture is tiles of 8 x 8 (4 bits a pixel), a tile map of 32 x 28 words and colours, each sent by one DMA. A call often sends more bytes than the
picture has (always $7000 for a map's tiles); what follows in the ROM goes along. Pictures are parts of the game: build/ only."""
import argparse, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *
import data_tiles

COPY_FAR, COPY = 0xB999AD, 0xB999B1                         # A = address, X = bank, Y = bytes; the VRAM address was set before
MAP_TILES, MAP_TILE_MAPS, MAP_PALETTES, MAPS = 0x80E13C, 0x80E170, 0x80E1A4, 13    # by picture of the map ($02): 4 bytes, 4 bytes, a word (address in bank $B9)
MAP_TILE_BYTES, MAP_TILE_MAP_BYTES, MAP_PALETTE_PIECES = 0x7000, 0x0700, 64


# tiles that take turns: every few frames the next of several pictures goes to the same place in VRAM. (who sends, first, bytes each, how many, what)
TURNS = [(0x8092B2, 0xF95B5E, 0x380, 4, "the big thing of the level's frame $80926B"), (0x809372, 0xD30000, 0xC0, 8, "tiles of the level's frame $809340"),
         (0x80E6B7, 0xC20000, 0x380, 8, "the map's moving tiles")]
TURN_TABLES = [(0x808BFC, 0xDE, 0x200, 8, "falling snow or rain, $808A00"), (0x808C0C, 0xDE, 0x400, 8, "falling snow or rain, $808B42")]     # a word for each picture, bank $DE


# sent by code of its own, not through the copy routine: (instruction behind the send, source, bytes, VRAM word address, what)
DIRECT = [(0x808B22, 0xDF0680, 0x400, 0x6000, "the tile map of the falling snow or rain, $808AF0")]
# a part of a piece that a call above has sent, sent again to the place it has there: (instruction behind the send, the piece, its bytes, its VRAM word address, bytes sent again, what)
AGAIN = [(0x80F8F3, 0xF1C2C7, 1216, 0x7460, 0x140, "the choice of game draws five rows of a game's box again, $80F8B0")]


# the letters: 96 of 8 x 8 with 2 bits a pixel (16 bytes each, as layer 3 takes them). The houses send them as they are ($80EE1B); the map ($80E59C, to VRAM $0800) and the
# parade with the false credits of the last fight ($81D323, to VRAM $1A00) write them word by word and 16 bytes 0 behind each: tiles of 4 bits
LETTERS, LETTER_COUNT = 0xE9D6DC, 96
LETTERS_SPREAD = [(0x80E5A8, 0x0800, "the map"), (0x81D32F, 0x1A00, "the parade and the false credits")]      # instruction that reads them, VRAM word address


def letters_spread():
    """the letters as tiles of 4 bits, as $80E59C and $81D323 write them to VRAM"""
    return b"".join(take(LETTERS + 16 * k, 16) + bytes(16) for k in range(LETTER_COUNT))


# written by a loop of the processor, not by DMA: (instruction that reads, source, bytes, VRAM word address, kind, what)
BY_LOOP = [(0x80BAE4, 0xEE964B, 0x3400, 0x0000, "tiles of mode 7", "the makers' logo: tiles of 64 bytes, one byte a pixel, written to the high bytes of VRAM. The loop writes $3400 bytes; the tiles end where pictures of sprites begin"),
           (0x80DFAA, 0xFA0700, 0x0600, 0x7800, "tile map of a screen", "the choice of players: $300 words, each with $1C00 added (palette 7)")]


def turns():
    """-> [(address, bytes, sender)] of every picture that takes turns"""
    out = [(first + k * size, size, "$%06X: %s" % (pc, what)) for pc, first, size, count, what in TURNS for k in range(count)]
    for table, bank, size, count, what in TURN_TABLES: out += [(bank << 16 | w(table + 2 * k), size, "table $%06X: %s" % (table, what)) for k in range(count)]
    return out


def copies():
    """every call of the copy routine in the listing, with the numbers loaded before it: [(caller, source or None, bytes or None, VRAM word address or None)]"""
    insns = json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"]
    out = []
    for k, (at, size, *_) in enumerate(insns):
        op = ROM[at]
        if not ((op == 0x22 and l(at + 1) == COPY_FAR) or (op == 0x20 and at >> 16 == 0x39 and w(at + 1) == COPY & 0xFFFF)): continue
        got, vram, before = {}, None, insns[max(0, k - 14):k]
        for j in range(len(before) - 1, -1, -1):
            at2, size2 = before[j][0], before[j][1]
            op2 = ROM[at2]
            if op2 in (0x20, 0x22, 0x4C, 0x5C, 0x60, 0x6B, 0x80): break
            name = {0xA9: "a", 0xA2: "x", 0xA0: "y"}.get(op2)
            if name and name not in got: got[name] = w(at2 + 1) if size2 == 3 else b(at2 + 1)
            if op2 == 0x8D and w(at2 + 1) == 0x2116 and vram is None and j and ROM[before[j - 1][0]] == 0xA9: vram = w(before[j - 1][0] + 1)
        source = (got["x"] & 0xFF) << 16 | got["a"] if "a" in got and "x" in got else None
        out.append((cpu(at), source, got.get("y"), vram))
    return out


def map_picture(n):
    """-> tiles (address), tile map (address), palette (address in $B9)"""
    return l(MAP_TILES + 4 * n), l(MAP_TILE_MAPS + 4 * n), 0xB90000 | w(MAP_PALETTES + 2 * n)


def claims(c):
    c.add(MAP_TILES, 4 * MAPS, "table", "screens/map_tiles_at", "docs/screens.md, $80E45F"); c.add(MAP_TILE_MAPS, 4 * MAPS, "table", "screens/map_tile_maps_at", "docs/screens.md, $80E45F")
    c.add(MAP_PALETTES, 2 * MAPS, "table", "screens/map_palettes_at", "docs/screens.md, $80E4AA")
    for table, bank, size, count, what in TURN_TABLES: c.add(table, 2 * count, "table", "screens/turns_at", what)
    for a, size, sender in turns(): c.add(a, size, "tiles that take turns", "screens/turns_%02X" % (cpu(off(a)) >> 16), sender)
    for pc, a, size, vram, what in DIRECT: c.add(a, size, "tile map of a screen", "screens/direct_%06X" % cpu(off(a)), what)
    c.add(LETTERS, 16 * LETTER_COUNT, "letters", "screens/letters", "$80EE1B (houses), $80E59C (map), $81D323 (parade)")
    for pc, a, size, vram, kind, what in BY_LOOP: c.add(a, size, kind, "screens/by_loop_%06X" % cpu(off(a)), "$%06X: %s" % (pc, what))
    blocks = {}
    for n in range(MAPS):
        tiles, tile_map, colours = map_picture(n)
        c.add(colours, 8 * MAP_PALETTE_PIECES, "palette", "palettes/map_%02d" % n, "table $80E1A4")
        c.add(tile_map, MAP_TILE_MAP_BYTES, "tile map of a screen", "screens/map_%02d_tile_map" % n, "table $80E170")
        used = 32 * (max(w(tile_map + 2 * i) & 0x3FF for i in range(MAP_TILE_MAP_BYTES // 2)) + 1)      # the tiles its tile map names; $7000 bytes are sent
        c.add(tiles, used, "tiles of a screen", "screens/map_%02d_tiles" % n, "table $80E13C; as many as the tile map names")
    for caller, source, size, vram in copies():
        if source is None or not size or size < 2 or source >> 16 in (0x7E, 0x7F) or (source >> 16 < 0x40 and not source & 0x8000) or source == LETTERS: continue
        blocks[source] = max(blocks.get(source, 0), size)
    # as with the sets of tiles: a block is taken to end where the next thing begins (find_assets.py lists what it would run into), and these come after all exact formats
    starts = sorted(blocks, key=off)
    for k, a in enumerate(starts):
        size = min(blocks[a], 0x10000 - (a & 0xFFFF))
        if k + 1 < len(starts) and off(starts[k + 1]) >> 16 == off(a) >> 16: size = min(size, off(starts[k + 1]) - off(a))
        c.add(a, size, "tiles or tile map of a screen", "screens/plain_%06X" % cpu(off(a)), "calls of $B999AD in bank $80, tables $80E13C")
    # last of all: what a map's picture sends behind the tiles that its tile map names, up to the $7000 bytes (not over the bank's end here: what lies there has its own name).
    # Sent to VRAM, never shown; find_assets.py ends each where something else begins
    for n in range(MAPS):
        tiles, tile_map, colours = map_picture(n)
        used = 32 * (max(w(tile_map + 2 * i) & 0x3FF for i in range(MAP_TILE_MAP_BYTES // 2)) + 1)
        c.add(tiles + used, min(MAP_TILE_BYTES, 0x10000 - (tiles & 0xFFFF)) - used, "sent with a picture, not shown", "screens/map_%02d_behind_the_tiles" % n, "table $80E13C: $7000 bytes are sent, the tile map names fewer tiles")


def picture_of_map(n, path=None):
    tiles, tile_map, colours = map_picture(n)
    pal = [colour(x) for x in data_tiles.palette(colours, MAP_PALETTE_PIECES)]
    px = [(0, 0, 0)] * (256 * 224)
    for ty in range(28):
        for tx in range(32):
            t = w(tile_map + 2 * (ty * 32 + tx))
            tile = tile4(ROM, off(tiles) + 32 * (t & 0x3FF))
            for i, v in enumerate(tile):
                x, y = (7 - i % 8 if t & 0x4000 else i % 8), (7 - i // 8 if t & 0x8000 else i // 8)
                px[(ty * 8 + y) * 256 + tx * 8 + x] = pal[(t >> 10 & 7) * 16 + v]
    path = path or os.path.join(OUT, "screens/map_%02d.png" % n)
    save_png(path, 256, 224, px)
    return path


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--map", type=int)
    a = ap.parse_args()
    if a.map is not None: print(picture_of_map(a.map)); return
    for caller, source, size, vram in copies():
        print("call at $%06X: %s, %s bytes to VRAM %s" % (caller, "$%06X" % source if source is not None else "a source that is not named there", size, "$%04X" % vram if vram is not None else "?"))
    for n in range(MAPS): print("map %2d: tiles $%06X, tile map $%06X, palette $%06X" % ((n,) + map_picture(n)))


if __name__ == "__main__":
    main()
