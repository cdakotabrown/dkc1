#!/usr/bin/env python3
"""Reads the pictures of the objects (sprites with their tiles), their boxes and their palettes. docs/formats.md, docs/loader.md

  tools/data_sprites.py                              how many pictures, sprites, tiles; what lies between them
  tools/data_sprites.py --picture 0x8C [--colours 0]  one picture (the number is the offset in the table, 4 * index) -> build/assets/sprites/008C.png
  tools/data_sprites.py --sheet 0 64 [--colours 0]    64 pictures from index 0 on, side by side

--colours: number of a palette of 15 colours in the list at $BC81CC (30 bytes each). Pictures are parts of the game: build/ only."""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *

PICTURES, PICTURE_COUNT, FIRST_WITH_TILES = 0xBBCC9C, 2749, 0x8C
BOXES, BOX_DATA, MORE_BOXES, MORE_BOX_COUNT = 0xBB8000, 0xBB9800, 0xBBA428, 20
SPRITE_PALETTES, SPRITE_PALETTE_BYTES = 0xBC81CC, 0xE86          # $DF0 that also exist darker (docs/loader.md), and two more behind them, to $BC9052 (c/enemies1_colour.c)


class Picture:
    def __init__(self, offset):
        """offset: what an object keeps in $0D11, 4 * index"""
        self.offset, self.address, self.layer = offset, l(PICTURES + offset), b(PICTURES + offset + 3)
        a = self.address
        self.brings_tiles = offset >= FIRST_WITH_TILES
        self.large, self.small, self.small_tile, self.small2, self.small2_tile = (b(a + i) for i in range(5))
        self.tiles, self.second_at, self.second = (b(a + 5), b(a + 6), b(a + 7) & 15) if self.brings_tiles else (0, 0, 0)
        self.head = 8 if self.brings_tiles else 5
        n = self.large + self.small + self.small2
        self.places = [(b(a + self.head + 2 * i), b(a + self.head + 2 * i + 1)) for i in range(n)]
        self.tiles_at = a + self.head + 2 * n
        self.size = self.head + 2 * n + 32 * (self.tiles + self.second)

    def sprites(self):
        """-> [(x, y, first tile counted from the object's own first tile, 16 or 8)] in the order they are drawn"""
        out, tile = [], 0
        for x, y in self.places[:self.large]:
            out.append((x, y, tile, 16))
            tile += 2
            if tile & 0x10: tile += 0x10
        for k, (x, y) in enumerate(self.places[self.large:self.large + self.small]): out.append((x, y, self.small_tile + k, 8))
        for k, (x, y) in enumerate(self.places[self.large + self.small:]): out.append((x, y, self.small2_tile + k, 8))
        return out

    def tile_data(self):
        """{tile counted from the object's first tile: 32 bytes}"""
        out = {k: take(self.tiles_at + 32 * k, 32) for k in range(self.tiles)}
        for k in range(self.second): out[self.second_at + k] = take(self.tiles_at + 32 * (self.tiles + k), 32)
        return out

    def queue_entries(self, vram):
        """what $BBA849 queues for the vblank when it shows this picture for an object whose first tile is at VRAM word address vram: [(bytes, VRAM word address, source)]"""
        out = [(32 * self.tiles, vram, self.tiles_at)]
        if self.second: out.append((32 * self.second, vram + 16 * self.second_at, self.tiles_at + 32 * self.tiles))
        return out

    def pixels(self, colours):
        """-> 256 x 256 (r, g, b, a); the object's place is about the middle"""
        px = [(0, 0, 0, 0)] * 65536
        data = self.tile_data()
        for x, y, tile, size in reversed(self.sprites()):                 # the first one is in front
            for part in range(4 if size == 16 else 1):
                t = data.get(tile + (part & 1) + 16 * (part >> 1))
                if t is None: continue
                for i, v in enumerate(tile4(t, 0)):
                    xx, yy = x + 8 * (part & 1) + i % 8, y + 8 * (part >> 1) + i // 8
                    if v and xx < 256 and yy < 256: px[yy * 256 + xx] = colours[v] + (255,)
        return px


def sprite_palette(n):
    """15 colours; number 0 of a sprite's 16 is always clear"""
    return [(0, 0, 0)] + [colour(w(SPRITE_PALETTES + 30 * n + 2 * i)) for i in range(15)]


def pictures():
    """{address: Picture}, each picture once (16 entries of the table are 0)"""
    out = {}
    for n in range(PICTURE_COUNT):
        if l(PICTURES + 4 * n) and l(PICTURES + 4 * n) not in out: out[l(PICTURES + 4 * n)] = Picture(4 * n)
    return out


def box(picture_offset):
    """x, y of the corner from the object's place (y downwards), width, height; None: the picture has none"""
    a = w(BOXES + picture_offset // 2)
    return tuple(sw(0xBB0000 | a + 2 * i) for i in range(4)) if a else None


def chain(a, end):
    """the pictures that stand one behind the other from a on, before end: [(address, bytes)], as long as the bytes read as pictures with tiles. For stretches that no table names"""
    out = []
    while a + 8 < end:
        large, small, small2, tiles, second = b(a), b(a + 1), b(a + 3), b(a + 5), b(a + 7) & 15
        size = 8 + 2 * (large + small + small2) + 32 * (tiles + second)
        if not (0 < large + small + small2 <= 60 and 0 < tiles + second <= 120 and a + size <= end and b(a + 7) < 16): break
        if tiles + second < (large * 4 + small + small2) // 4 or tiles + second > large * 4 + small + small2: break     # about as many tiles as its sprites show
        out.append((a, size)); a += size
    return out


def claims(c):
    src = "docs/loader.md, $BBA849"
    c.add(PICTURES, 4 * PICTURE_COUNT, "table", "sprites/picture_table", src)
    for a, p in sorted(pictures().items()): c.add(a, p.size, "sprite picture", "sprites/pictures_bank_%02X" % (cpu(off(a)) >> 16), src)
    c.add(BOXES, 2 * PICTURE_COUNT, "table", "sprites/box_of_picture", "docs/loader.md, $BBA4D5")
    used = sorted({w(BOXES + 2 * n) for n in range(PICTURE_COUNT)} - {0})
    c.add(0xBB0000 | used[0], used[-1] + 8 - used[0], "box", "sprites/boxes", "docs/loader.md, $BBA4D5")       # some begin inside of another one
    c.add(MORE_BOXES, 8 * MORE_BOX_COUNT, "box", "sprites/boxes_by_number", "docs/loader.md, $BBA428")
    c.add(SPRITE_PALETTES, SPRITE_PALETTE_BYTES, "palette", "palettes/sprites", "docs/loader.md, docs/objects.md ($BDF214)")


def sheet(first, count, palette, path, across=8):
    cell = 128
    rows = (count + across - 1) // across
    px = [(40, 40, 60, 255)] * (across * cell * rows * cell)
    for k in range(count):
        if not l(PICTURES + 4 * (first + k)): continue
        p = Picture(4 * (first + k)).pixels(sprite_palette(palette))
        for y in range(cell):
            for x in range(cell):
                v = p[(y + 64) * 256 + x + 64]
                if v[3]: px[(k // across * cell + y) * across * cell + k % across * cell + x] = v
    save_png(path, across * cell, rows * cell, px)
    return path


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--picture"); ap.add_argument("--sheet", nargs=2, type=int); ap.add_argument("--colours", type=int, default=0); ap.add_argument("-o")
    a = ap.parse_args()
    if a.picture:
        n = int(a.picture, 0)
        p = Picture(n)
        path = a.o or os.path.join(OUT, "sprites/%04X.png" % n)
        save_png(path, 256, 256, [v if v[3] else (40, 40, 60, 255) for v in p.pixels(sprite_palette(a.colours))])
        print("picture $%04X at $%06X: %d large, %d + %d small sprites, %d + %d tiles, %d bytes; box %s -> %s" % (n, p.address, p.large, p.small, p.small2, p.tiles, p.second, p.size, box(n), path))
    elif a.sheet:
        print(sheet(a.sheet[0], a.sheet[1], a.colours, a.o or os.path.join(OUT, "sprites/sheet_%04d.png" % a.sheet[0])))
    else:
        ps = pictures()
        print("%d entries, %d different pictures, %d bytes; %d large and %d small sprites, %d tiles; the most in one: %d large, %d small, %d tiles" % (
            PICTURE_COUNT, len(ps), sum(p.size for p in ps.values()), sum(p.large for p in ps.values()), sum(p.small + p.small2 for p in ps.values()),
            sum(p.tiles + p.second for p in ps.values()), max(p.large for p in ps.values()), max(p.small + p.small2 for p in ps.values()), max(p.tiles + p.second for p in ps.values())))
        print("boxes: %d pictures have one, %d different" % (sum(1 for n in range(PICTURE_COUNT) if w(BOXES + 2 * n)), len({w(BOXES + 2 * n) for n in range(PICTURE_COUNT)} - {0})))


if __name__ == "__main__":
    main()
