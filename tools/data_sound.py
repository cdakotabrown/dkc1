#!/usr/bin/env python3
"""Where the sound lies in the ROM: the sound CPU's program, songs, effects, samples and the lists that name them. docs/formats.md, docs/sound.md

  tools/data_sound.py            the blocks with address and size
  tools/data_sound.py --wav 5    sample 5 as build/assets/sound/sample_05.wav (the sound chip's packing undone, 32 kHz as if played at its own pitch)

What is in the songs and effects is read by tools/spcsong.py (area sound), the program by tools/spcdis.py. Sound is a part of the game: build/ only."""
import argparse, os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from data_rom import *

LOADER, LOADER_BYTES, DRIVER, DRIVER_BYTES = 0x8AA342, 0x28, 0x8AA36E, 0x0D7B          # the driver has 4 bytes (0) before it, as if it had a head
SONGS, SONG_COUNT, SONG_SAMPLES, SAMPLE_LISTS, SAMPLE_LISTS_END = 0x8AB15E, 27, 0x8AB212, 0x8AB24A, 0x8AB3F6
SAMPLES, SAMPLE_COUNT, EFFECTS = 0x89FF00, 70, 0xC92D95


def block(a):
    """a block with its head: bytes, address in the sound memory -> (size in ROM with the head, address there)"""
    return 4 + w(a), w(a + 2)


def sample(n):
    """-> address of the data, bytes, loop (offset from the start)"""
    a = l(SAMPLES + 3 * n)
    return a + 4, w(a + 2), w(a)


def decode(n):
    """the sample as numbers of 16 bits: blocks of 9 bytes, a head (shift, filter, loop, end) and 16 values of 4 bits"""
    a, size, _ = sample(n)
    out, p1, p2 = [], 0, 0
    for k in range(size // 9):
        head = b(a + 9 * k)
        shift, filt = head >> 4, head >> 2 & 3
        for i in range(16):
            v = b(a + 9 * k + 1 + i // 2) >> (0 if i & 1 else 4) & 15
            if v & 8: v -= 16
            s = (v << shift) >> 1 if shift <= 12 else (-2048 if v < 0 else 0)
            if filt == 1: s += p1 - (p1 >> 4)
            elif filt == 2: s += 2 * p1 - (3 * p1 >> 5) - p2 + (p2 >> 4)
            elif filt == 3: s += 2 * p1 - (13 * p1 >> 6) - p2 + (3 * p2 >> 4)
            s = max(-32768, min(32767, s))
            s = ((s * 2) & 0xFFFF)
            if s & 0x8000: s -= 65536
            s >>= 1
            p2, p1 = p1, s
            out.append(s)
        if head & 1: break
    return out


def claims(c):
    src = "docs/sound.md"
    c.add(LOADER, LOADER_BYTES, "sound program", "sound/loader", src); c.add(DRIVER, 4 + DRIVER_BYTES, "sound program", "sound/driver", src + ", tools/spcdis.py")
    c.add(SONGS, 3 * SONG_COUNT, "table", "sound/songs_at", src); c.add(SONG_SAMPLES, 2 * 28, "table", "sound/sample_lists_at", src)
    c.add(SAMPLE_LISTS, SAMPLE_LISTS_END - SAMPLE_LISTS, "table", "sound/sample_lists", src); c.add(SAMPLES, 3 * SAMPLE_COUNT, "table", "sound/samples_at", src)
    c.add(EFFECTS, block(EFFECTS)[0], "sound effects", "sound/effects", src + ", tools/spcsong.py")
    for n in range(SONG_COUNT): c.add(l(SONGS + 3 * n), block(l(SONGS + 3 * n))[0], "song", "sound/song_%02X" % n, src + ", tools/spcsong.py")
    for n in range(SAMPLE_COUNT): c.add(sample(n)[0] - 4, 4 + sample(n)[1], "sample", "sound/samples", src)


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--wav", type=int)
    a = ap.parse_args()
    if a.wav is not None:
        data = decode(a.wav)
        path = os.path.join(OUT, "sound/sample_%02d.wav" % a.wav)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        body = struct.pack("<%dh" % len(data), *data)
        open(path, "wb").write(b"RIFF" + struct.pack("<I", 36 + len(body)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, 32000, 64000, 2, 16) + b"data" + struct.pack("<I", len(body)) + body)
        print("sample %d: %d values, loop at %d -> %s" % (a.wav, len(data), sample(a.wav)[2] // 9 * 16, path))
        return
    print("loader $%06X %d bytes; driver $%06X %d bytes; effects $%06X %d bytes to $%04X" % (LOADER, LOADER_BYTES, DRIVER + 4, DRIVER_BYTES, EFFECTS, *block(EFFECTS)))
    for n in range(SONG_COUNT): print("song %02X  $%06X  %5d bytes with the head, to $%04X" % (n, l(SONGS + 3 * n), *block(l(SONGS + 3 * n))))
    for n in range(SAMPLE_COUNT): print("sample %2d  $%06X  %5d bytes, loop at %d" % ((n,) + sample(n)))


if __name__ == "__main__":
    main()
