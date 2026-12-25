#!/usr/bin/env python3
"""What the readers of the cartridge's data (tools/data_*.py) share: the ROM, addresses, and the list of what each reader says it knows.

A reader has a function claims(c): it calls c.add(address, bytes, kind, name) for each stretch of the ROM whose format it reads, and nothing else. tools/find_assets.py
puts all of them together into cfg/assets.txt; tools/check_assets.py looks whether they overlap. Formats: docs/formats.md."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game

SIZE = 0x400000
ROM = open(os.path.join(game.DIR, game.ROM), "rb").read()
OUT = os.path.join(game.ROOT, "build/assets")


def off(a):
    """ROM offset of a CPU address (HiROM: banks $C0-$FF, and the upper halves of $80-$BF and $00-$3F)"""
    return a & 0x3FFFFF


def cpu(o):
    """the address the game uses for an offset: $80-$BF for the upper half of a bank, $C0-$FF for the lower"""
    return (0x800000 if o & 0x8000 else 0xC00000) | o


def b(a): return ROM[a & 0x3FFFFF]
def w(a): return ROM[a & 0x3FFFFF] | ROM[(a + 1) & 0x3FFFFF] << 8
def l(a): return w(a) | b(a + 2) << 16
def sb(a): return b(a) - 256 if b(a) & 0x80 else b(a)
def sw(a): return w(a) - 65536 if w(a) & 0x8000 else w(a)
def take(a, n): return ROM[a & 0x3FFFFF:(a & 0x3FFFFF) + n]


class Claims:
    def __init__(self): self.list = []                 # (offset, bytes, kind, name, source)

    def add(self, address, n, kind, name, source):
        """source: the document or routine that the knowledge comes from, in a few words"""
        if n > 0: self.list.append((off(address), n, kind, name, source))


def colour(v):
    """a colour of the console (15 bits, red lowest) -> (r, g, b) of 8 bits"""
    return ((v & 31) * 255 // 31, (v >> 5 & 31) * 255 // 31, (v >> 10 & 31) * 255 // 31)


def tile4(data, at):
    """one tile of 8 x 8 with 4 bits a pixel, as the picture chip keeps it -> 64 numbers"""
    out = []
    for y in range(8):
        p0, p1, p2, p3 = data[at + 2 * y], data[at + 2 * y + 1], data[at + 16 + 2 * y], data[at + 17 + 2 * y]
        for x in range(7, -1, -1): out.append((p0 >> x & 1) | (p1 >> x & 1) << 1 | (p2 >> x & 1) << 2 | (p3 >> x & 1) << 3)
    return out


def tile2(data, at):
    out = []
    for y in range(8):
        p0, p1 = data[at + 2 * y], data[at + 2 * y + 1]
        for x in range(7, -1, -1): out.append((p0 >> x & 1) | (p1 >> x & 1) << 1)
    return out


def save_png(path, width, height, pixels):
    """pixels: a list of (r, g, b) or (r, g, b, a), row by row. Only into build/: pictures are parts of the game"""
    import struct, zlib
    path = os.path.abspath(path)
    if not path.startswith(os.path.join(game.ROOT, "build") + os.sep): sys.exit("pictures of the game only into build/")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    n = len(pixels[0])
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        for p in pixels[y * width:(y + 1) * width]: raw += bytes(p)
    chunk = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6 if n == 4 else 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b""))
