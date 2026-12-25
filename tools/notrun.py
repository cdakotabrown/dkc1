#!/usr/bin/env python3
"""Instructions of the listing in a range that no compared call has run (bit 8 in the files of tools/ccheck.py --cover), as runs: first-last(how many).

  tools/notrun.py <lo> <hi> [cover file ...]        e.g. tools/notrun.py 818000 81FFFF; without files: build/check/acc/cover_*.bin

Unlike tools/left.py --never it asks nothing about routines or areas: any range, any cover files."""
import glob, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
if len(sys.argv) < 3 or sys.argv[1].startswith("-"): print(__doc__); sys.exit(2)
files = sys.argv[3:] or sorted(glob.glob(os.path.join(game.ROOT, "build/check/acc/cover_*.bin")))
if not files: sys.exit("notrun: no cover file (tools/ccheck.py --cover FILE)")
lo, hi = int(sys.argv[1], 16) & 0x3FFFFF, int(sys.argv[2], 16) & 0x3FFFFF
cov = bytearray(0x400000)
for f in files:
    for i, b in enumerate(open(f, "rb").read()):
        if b: cov[i] |= b
ins = sorted(i[0] for i in json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"] if lo <= i[0] <= hi)
no = [o for o in ins if not cov[o] & 8]
runs = []
pos = {o: k for k, o in enumerate(ins)}
for o in no:
    if runs and pos[o] - pos[runs[-1][1]] == 1: runs[-1][1] = o; runs[-1][2] += 1
    else: runs.append([o, o, 1])
print("$%06X-$%06X: %d instructions, %d compared, %d not" % (lo | 0x800000, hi | 0x800000, len(ins), len(ins) - len(no), len(no)))
print(" ".join("%06X-%04X(%d)" % (a | 0x800000, b & 0xFFFF, n) for a, b, n in runs))
