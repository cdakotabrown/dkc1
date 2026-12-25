#!/usr/bin/env python3
"""The camera's zones under water, read from the ROM as c/ground_zones.c reads them (docs/ground.md "Camera zones"), for tools/play.py.

  tools/playzones.py [first last]     prints the zones (numbers) with their links

A zone: the rectangle of places the picture's upper left corner may have (x, width, y, height; the picture is $100 x $E0), and links. A link: side (0 left, 1 right,
2 up, 3 down), condition (0 none, 1 only while the Kong is in a passage, type $5D, whose mask is given; 2 only if the picture stands beside or above the
neighbour), the neighbour's number. Nothing is kept in a file."""
import os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ROM = open(os.path.join(ROOT, "baserom/game.sfc"), "rb").read()
TABLE = 0xACAE                      # $B8ACAE, the table for the look under water


def r8(a): return ROM[0x380000 + a]
def r16(a): return r8(a) | r8(a + 1) << 8


def zones():
    """[(x, width, y, height, [(side, condition, neighbour, mask)])], by number"""
    n = r16(TABLE) // 2 - 1         # the first record begins behind the addresses, the last of which is the end
    out = []
    for i in range(n):
        z, end = TABLE + r16(TABLE + 2 * i), TABLE + r16(TABLE + 2 * i + 2)
        links, at = [], z + 6
        while at < end:
            link = r8(at); at += 1
            step, kind = link & 15, link >> 4
            if step == 0: to = r8(at); at += 1
            else: to = i + (step if step < 8 else step - 16)
            mask = 0
            if kind % 3 == 1: mask = r8(at); at += 1
            links.append((kind // 3, kind % 3, to, mask))
        out.append((r16(z), r8(z + 2) * 4, r16(z + 3), r8(z + 5) * 4, links))
    return out


if __name__ == "__main__":
    zs = zones()
    lo, hi = (int(sys.argv[1]), int(sys.argv[2])) if len(sys.argv) > 2 else (0, len(zs) - 1)
    for i in range(lo, hi + 1):
        x, w, y, h, links = zs[i]
        print("zone %3d: x %04X-%04X y %04X-%04X  %s" % (i, x, x + w, y, y + h, "  ".join("%s%s->%d" % ("LRUD"[s], ("", "(passage %02X)" % m, "(beside)")[c], to) for s, c, to, m in links)))
