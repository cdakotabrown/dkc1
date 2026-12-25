#!/usr/bin/env python3
"""Recordings of buttons played by the original's code (NATIVE=0) and with the readable C in place (NATIVE=1): every fingerprint of memory and the END line must be equal.
tools/replaycheck.py does the same for the recordings of Mesen2 (build/lockstep); here are the ones made with our own program, which hold nothing but buttons
(docs/play.md; tools/mk_recs.py makes those of the screens' rare branches).

  tools/reccheck.py [--exe build/tests/dkc1_headless] [--only area] [--every 5] [--recs build/recs] name ...

name: <recs>/<name>.rec, or the path of a .rec file (build/play/level1.rec). Compared, left out and spoiled (NATIVE_POISON) as in tools/playcheck.py. --every 1 looks after every
logic frame: use it for what lives for one frame only. The default program is what `make test` builds from the published files. Exit code 1 unless all are identical."""
import argparse, os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
ROOT = game.ROOT
from ccheck import only

def play(exe, rec, native, names="", every=5, more=None):
    env = dict(os.environ, HASH_EVERY=str(every), NATIVE=native, REC=rec, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", **(more or {}))
    if native != "0": env["NATIVE_POISON"] = "1"
    if names: env["NATIVE_ONLY"] = names
    p = game.run_limited(["nice", exe, "--enhanced", os.path.join(game.DIR, game.ROM)], 900, env=env, capture_output=True, text=True, errors="replace")
    return [l for l in p.stdout.splitlines() if l.startswith(("LS ", "LD "))], [l for l in p.stdout.splitlines() if l.startswith(("END", "STATES", "TYPES", "MARKS"))], p.returncode, p.stderr.strip()[-300:]

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument("names", nargs="+"); ap.add_argument("--exe", default="build/tests/dkc1_headless"); ap.add_argument("--recs", default="build/recs", help="the folder of the recordings"); ap.add_argument("--only"); ap.add_argument("--every", type=int, default=5); ap.add_argument("--dma", action="store_true", help="the DMA registers too the DMA registers too (only a test build that knows FRAMES_TEST_DMA prints them, docs/frames.md)")
    a = ap.parse_args(); os.chdir(ROOT); bad = total = 0
    for n in a.names:
        rec = n if os.path.exists(n) else os.path.join(a.recs, n + ".rec")
        if not os.path.exists(rec): bad += 1; print("FAIL %s: no recording %s" % (n, rec)); continue
        more = {"FRAMES_TEST_DMA": "1"} if a.dma else None
        x, ex, rc1, e1 = play(a.exe, rec, "0", every=a.every, more=more); y, ey, rc2, e2 = play(a.exe, rec, "1", only(a.only) if a.only else "", a.every, more)
        err = ""
        if rc1 or rc2: err = "exit %d/%d %s %s" % (rc1, rc2, e1, e2)
        else:
            d = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), None)
            if d is not None: err = "first difference at logic frame %s: %s | %s" % (x[d].split()[1], x[d], y[d])
            elif len(x) != len(y) or len(x) < 20: err = "%d fingerprints without the C, %d with it" % (len(x), len(y))
            elif ex != ey or not ex: err = "the ends differ: %s | %s" % (ex[:1], ey[:1])
        total += len(x)
        if err: bad += 1; print("FAIL %s: %s" % (n, err))
        else: print("same %s: %d fingerprints; %s" % (n, len(x), ex[0]))
    print("%d of %d recordings identical, %d fingerprints" % (len(a.names) - bad, len(a.names), total)); sys.exit(bad != 0)

if __name__ == "__main__":
    main()
