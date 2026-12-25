#!/usr/bin/env python3
"""A list of the recordings of build/play for those who look for one that reaches their code: build/play/INDEX.txt.

  tools/playindex.py [--exe build/play/dkc1_headless] [name ...]      without names: every build/play/*.rec that is finished (no .part.rec)

Each recording is played once in the program (REC=, with PEEK= on a few words). A line says: the level it is entered in, logic frames, what it reached,
the rooms it was in (hex, in order: bonus rooms and other starts show here), lives lost, Kongs lost, an animal mounted (KongAnimal $0512/$0514 not 0;
state $16 is the mounting itself), and the states of a Kong and the object types that ran (as REC= prints them). Nothing but what the program shows is used."""
import argparse, glob, os, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "build/play")
ROM = os.path.join(ROOT, "baserom/game.sfc")
PEEK = [(0x1C, 2), (0x3E, 2), (0x575, 2), (0x579, 2), (0x512, 4), (0x56F, 2), (0x51A, 2), (0x42, 2)]


def one(exe, name):
    path = os.path.join(OUT, name + ".rec")
    head = open(path).readline().split()
    out = subprocess.run(["nice", exe, "--parity", ROM], capture_output=True, text=True, timeout=900,
                         env=dict(os.environ, REC=path, PEEK=",".join("%X:%d" % p for p in PEEK))).stdout.splitlines()
    rooms, lives, two, lost, kongs, animal, n, over, turns, who = [], None, None, 0, 0, set(), 0, False, 0, None
    for l in out:
        if not l.startswith("F "): continue
        b = bytes.fromhex(l.split()[3]); w = lambda i: b[i] | b[i + 1] << 8
        screen, room, lv, flags, a1, a2, kong, bright = w(0), w(2), w(4), w(6), w(8), w(10), w(12), w(14) & 0xFF
        n += 1
        if screen == 0xDEAC: over = True
        if screen not in (0x80A9, 0xA98E) or bright != 0x0F: continue      # a level's frame: $80A9 inside its wai, $A98E at the end of its logic
        if not rooms or rooms[-1] != room: rooms.append(room)
        if lives is not None and lv < lives: lost += lives - lv
        if two is not None and (flags & 1) < two: kongs += 1
        lives, two = lv, flags & 1
        if who is not None and kong != who: turns += 1
        who = kong
        for a in (a1, a2):
            if a: animal.add(a)
    end = [l for l in out if l.startswith("END ")]
    marks = [l.split()[1] for l in out if l.startswith("MARKS ")]
    done = [i for i in range(0xE6) if marks and int(marks[0][2 * i:2 * i + 2], 16) & 1]
    st = [l[7:] for l in out if l.startswith("STATES ")]
    ty = [l[6:] for l in out if l.startswith("TYPES ")]
    what = []
    if done: what.append("finished: " + " ".join(map(str, done)))
    if lost: what.append("%d lives lost" % lost)
    if kongs: what.append("a Kong lost %d times" % kongs)
    if animal: what.append("animal mounted (KongAnimal %s)" % " ".join("%04X" % a for a in sorted(animal)))
    if turns: what.append("the Kongs changed places %d times" % turns)
    if over: what.append("game over")
    return "%-16s level %-4s %6d logic frames | %s | rooms %s | %s\n    states %s\n    types %s\n" % (
        name, head[2], n, end[0] if end else "DID NOT REACH ITS END", " ".join("%02X" % r for r in rooms), "; ".join(what) or "-", st[0] if st else "?", ty[0] if ty else "?")


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("names", nargs="*"); ap.add_argument("--exe", default=os.path.join(ROOT, "build/play/dkc1_headless"))
    a = ap.parse_args()
    names = a.names or sorted((os.path.basename(f)[:-4] for f in glob.glob(os.path.join(OUT, "*.rec")) if not f.endswith(".part.rec") and ".guide" not in f),
                              key=lambda s: (len(s), s))
    path = os.path.join(OUT, "INDEX.txt")
    old = {}
    if a.names and os.path.exists(path):
        cur = None
        for l in open(path).read().splitlines(True):
            if l.startswith("#"): continue
            if not l.startswith(" "): cur = l.split()[0]; old[cur] = ""
            if cur: old[cur] += l
    for nm in names: old[nm] = one(a.exe, nm); print(old[nm], end="", flush=True)
    head = ("# Recordings of buttons in build/play (tools/play.py; made by tools/playindex.py, do not edit). Play one: REC=build/play/<name>.rec <program> --parity <rom>;\n"
            "# against Mesen2: tools/pclockstep.py --scenario play:<name>, which leaves build/lockstep/play<name>_1.replay for tools/replaycheck.py and ccheck.py --replays.\n"
            "# level -1: from power-on as the game is; level n: the first level loaded is n (as LEVEL=n). Rooms, states and types in hex.\n")
    open(path, "w").write(head + "".join(old[k] for k in sorted(old, key=lambda s: (len(s), s))))


if __name__ == "__main__":
    main()
