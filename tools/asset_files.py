#!/usr/bin/env python3
"""The asset files that the program writes at its first start: which files, and which bytes of the ROM each holds. docs/assets.md, "The asset files".

  tools/asset_files.py [--catalogue FILE]            writes pc/src/assets_table.h from cfg/assets.txt (or another account in the same form)
  tools/asset_files.py --check [--catalogue FILE]    is pc/src/assets_table.h what this would write now? Does it hold every byte of the ROM once?
  tools/asset_files.py --list                        the files: name, pieces, bytes

The table holds names, places and sizes, and for each file of SUMMED bytes and more the first 8 bytes of the SHA-1 of its contents: no contents. (The sum of 2 or 4
bytes would give them away to anybody who tries all values; those files have 0 there and are seen by the SHA-1 of the whole ROM, which assets.c compares at every start.) A line of the account becomes a
part of the file its name says (`sound/song_03` -> sound/song_03.bin); the zeros, which have no name there, are unknown/zeros.bin. Each sample gets a file
of its own (sound/sample_NN.wav), cut from the ROM's list of samples (tools/data_sound.py), and each list of colours one (palettes/NAME.png).
The program refuses a table that does not cover the whole ROM (assets.c, check_image): this tool does not write one.
After ../dkc2/tools/find_assets.py, write_table (same author)."""
import argparse, hashlib, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from data_rom import ROM, SIZE, off
import data_sound

TABLE = os.path.join(game.ROOT, "pc/src/assets_table.h")
ZEROS = "unknown/zeros"
SUMMED = 32


def account(path):
    """-> [(offset, bytes, kind, name)], in the order of the ROM"""
    rows = []
    for line in open(path):
        line = line.split(";")[0]
        f = line.split()
        if not f or f[0].startswith("#"): continue
        rows.append((off(int(f[0], 16)), int(f[1]), f[2], f[3]))
    return sorted(rows)


def good(name):
    return re.sub(r"[^A-Za-z0-9_./-]", "_", name)


def files(rows):
    """-> {file name: [[offset, bytes], ...]}"""
    out = {}
    samples = {}
    for n in range(data_sound.SAMPLE_COUNT):
        at, size, _ = data_sound.sample(n)
        samples.setdefault((off(at - 4), 4 + size), n)       # two numbers may name the same sample: one file, the lower number
    in_sample = bytearray(SIZE)
    for (at, size), n in samples.items():
        if any(in_sample[at:at + size]): sys.exit("asset_files.py: sample %d lies over another one" % n)
        in_sample[at:at + size] = b"\1" * size
        out["sound/sample_%02d.wav" % n] = [[at, size]]
    for at, size, kind, name in rows:
        name = ZEROS if name == "-" else good(name)
        ending = ".png" if kind == "palette" and size % 2 == 0 else ".bin"
        k = at
        while k < at + size:                                 # what a sample's file holds is not held twice
            if in_sample[k]: k += 1; continue
            e = k
            while e < at + size and not in_sample[e]: e += 1
            pieces = out.setdefault(name + ending, [])
            if pieces and pieces[-1][0] + pieces[-1][1] == k: pieces[-1][1] += e - k
            else: pieces.append([k, e - k])
            k = e
    for name in [n for n in out if n.endswith(".png")]:      # a PNG has at most 256 colours of 15 bits: longer lists in parts, others stay plain
        pieces = out.pop(name)
        if len(pieces) != 1: out[name[:-4] + ".bin"] = pieces; continue
        at, size = pieces[0]
        parts = [(k, min(512, at + size - k)) for k in range(at, at + size, 512)]
        for i, (k, n) in enumerate(parts):
            plain = any(ROM[j + 1] & 0x80 for j in range(k, k + n, 2))
            out[name[:-4] + ("_%02d" % i if len(parts) > 1 else "") + (".bin" if plain else ".png")] = [[k, n]]
    return out


def text(table):
    out = ["/* Written by tools/asset_files.py: do not edit. The files of assets/, the places in the ROM that each is made of (offset, bytes), and a checksum of its contents:",
           " * the first 8 bytes of their SHA-1; 0 for files under %d bytes, whose sum would tell the bytes. No contents. What they are: cfg/assets.txt, docs/assets.md */" % SUMMED, "static const AssetPiece asset_pieces[] = {"]
    rows, line, n = [], "   ", 0
    for name in sorted(table):
        body = b"".join(ROM[at:at + size] for at, size in table[name])
        rows.append('    { "%s", %d, %d, %d, 0x%sull },' % (name, n, len(table[name]), len(body), hashlib.sha1(body).hexdigest()[:16] if len(body) >= SUMMED else "0"))
        n += len(table[name])
        for at, size in table[name]:
            item = " {0x%X,%d}," % (at, size)
            if len(line) + len(item) > 170: out.append(line); line = "   "
            line += item
    return "\n".join(out + [line, "};", "static const AssetFile asset_files[] = {"] + rows + ["};", ""])


def whole(table):
    """every byte in exactly one file"""
    count = bytearray(SIZE)
    for name, pieces in table.items():
        for at, size in pieces:
            for k in range(at, at + size): count[k] += 1
    return count.count(0), SIZE - count.count(0) - count.count(1)


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--catalogue", default=os.path.join(game.ROOT, "cfg/assets.txt"))
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--list", action="store_true")
    a = ap.parse_args()
    table = files(account(a.catalogue))
    missing, twice = whole(table)
    if missing or twice: sys.exit("asset_files.py: FAIL: %d bytes of the ROM in no file, %d in more than one" % (missing, twice))
    if a.list:
        for name in sorted(table): print("%-44s %4d %8d" % (name, len(table[name]), sum(s for _, s in table[name])))
        return
    kinds = {}
    for name in table: kinds[name[-3:]] = kinds.get(name[-3:], 0) + 1
    say = "%d files (%s), %d pieces, every byte of the ROM in exactly one" % (len(table), ", ".join("%d %s" % (kinds[k], k) for k in sorted(kinds)), sum(len(p) for p in table.values()))
    if a.check:
        if not os.path.exists(TABLE) or open(TABLE).read() != text(table): sys.exit("asset_files.py: FAIL: pc/src/assets_table.h is not what %s gives now" % os.path.relpath(a.catalogue, game.ROOT))
        print("asset_files.py: PASS: pc/src/assets_table.h is what %s gives: %s" % (os.path.relpath(a.catalogue, game.ROOT), say))
        return
    with open(TABLE, "w") as f: f.write(text(table))
    print("asset_files.py: wrote pc/src/assets_table.h: " + say)


if __name__ == "__main__":
    main()
