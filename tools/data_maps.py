#!/usr/bin/env python3
"""Reads the maps of the levels: the map of blocks, the blocks (4 x 4 tiles), the shapes of the ground. docs/formats.md, docs/ground.md

  tools/data_maps.py                    the 14 maps: where, how large, how many blocks
  tools/data_maps.py --picture 22       level 22's map put together with its tiles and colours -> build/assets/maps/level_022.png (see --x, --width)
  tools/data_maps.py --shapes 0         the ground of map 0 as a picture of heights

Pictures are parts of the game: build/ only."""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *

MAPS, BLOCKS, VRAM, SHAPES, SHAPE_COUNT, ROUTINE, COUNT = 0x818B94, 0x818BBE, 0x818BE8, 0x818C04, 0x818C2E, 0x818C4A, 14
IN_ROWS = {0x8168: 64, 0x831B: 64}          # the ground routines of the maps that are stored in rows of 64 blocks (water, ice cave); all others: columns of 16
LAYER_2 = 0x4B00                            # where a second map of the same blocks begins, for the looks that have one ($818B6B)


class Map:
    def __init__(self, n):
        self.n = n
        self.map, self.blocks, self.shapes = l(MAPS + 3 * n), l(BLOCKS + 3 * n), l(SHAPES + 3 * n)
        if self.blocks >> 16 == 0: self.blocks |= self.map & 0xFF0000          # bank 0: the map's bank
        self.vram, self.shape_count, self.routine = w(VRAM + 2 * n), w(SHAPE_COUNT + 2 * n), w(ROUTINE + 2 * n)
        self.rows = self.routine in IN_ROWS
        # The map ends where its blocks begin, or, when they lie in another bank, where its shapes begin. Nothing in the ROM says so: it is how the 14 lie (the check: tools/check_assets.py maps)
        ends = [a for a in (self.blocks, self.shapes) if a >> 16 == self.map >> 16 and a > self.map]
        self.size = min(ends) - self.map
        self.words = [w(self.map + 2 * i) for i in range(self.size // 2)]
        self.block_count = max(x & 0x3FFF for x in self.words) + 1
        self.across = 64 if self.rows else self.size // 32                      # blocks from left to right
        self.down = self.size // 128 if self.rows else 16

    def word(self, x, y, layer=0):
        """the map's word at block x, y: bits 0-13 block, 14 turned left-right, 15 upside down"""
        i = y * 64 + x if self.rows else x * 16 + y
        i += layer * LAYER_2 // 2
        return self.words[i] if 0 <= i < len(self.words) else 0

    def tiles(self, x, y, layer=0):
        """the 16 tile words (as the picture chip takes them) of the block at x, y, row by row, turned as the map says"""
        v = self.word(x, y, layer)
        at = self.blocks + (v & 0x3FFF) * 32
        out = []
        for r in range(4):
            for c in range(4):
                rr, cc = (3 - r if v & 0x8000 else r), (3 - c if v & 0x4000 else c)
                out.append(w(at + 8 * rr + 2 * cc) ^ (v & 0xC000))
        return out

    def shape(self, block):
        """two bytes for the halves of a block: bits 0-5 form, 6 and 7 flags (docs/ground.md). Blocks from shape_count on have none"""
        return (b(self.shapes + 2 * block), b(self.shapes + 2 * block + 1)) if block < self.shape_count else (0, 0)


def claims(c):
    src = "tables $818B94-$818C65, docs/ground.md"
    for n in range(COUNT):
        m = Map(n)
        c.add(m.map, m.size, "map of blocks", "maps/map_%02d" % n, src)
        c.add(m.blocks, m.block_count * 32, "blocks of tiles", "maps/blocks_%02d" % n, src)
        c.add(m.shapes, m.shape_count * 2, "shapes of the ground", "maps/shapes_%02d" % n, src)
    for a, n, name in ((MAPS, 3, "map"), (BLOCKS, 3, "blocks"), (VRAM, 2, "vram"), (SHAPES, 3, "shapes"), (SHAPE_COUNT, 2, "shape_count")):
        c.add(a, n * COUNT, "table", "maps/table_" + name, src)


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--picture", type=int); ap.add_argument("--x", type=int, default=0); ap.add_argument("--y", type=int, default=0); ap.add_argument("--width", type=int, default=64)
    ap.add_argument("--height", type=int, default=16); ap.add_argument("--shapes", type=int); ap.add_argument("-o")
    a = ap.parse_args()
    if a.picture is not None:
        import data_levels
        print(data_levels.picture(a.picture, a.x, a.y, a.width, a.height, a.o))
    elif a.shapes is not None:
        import data_levels
        print(data_levels.shapes_picture(a.shapes, a.x, a.width, a.o))
    else:
        for n in range(COUNT):
            m = Map(n)
            print("map %2d  $%06X %5d bytes, %4d x %3d blocks in %s; blocks $%06X: %3d, %d with a shape ($%06X); VRAM $%04X; ground routine $81%04X" %
                  (n, m.map, m.size, m.across, m.down, "rows" if m.rows else "columns", m.blocks, m.block_count, m.shape_count, m.shapes, m.vram, m.routine))


if __name__ == "__main__":
    main()
