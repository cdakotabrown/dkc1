#!/usr/bin/env python3
"""Recordings of build/lockstep played with the readable C in place (NATIVE=1) and by the original's code (NATIVE=0): every 5th logic frame the fingerprints must be equal;
with `--every 1` in every logic frame (about five times the output; it sees what lives for one frame only, such as registers pushed into the buffer of sprites).

  tools/replaycheck.py [--exe build/pc/dkc1_headless] [--only area] [--jobs 4] [name ...]       without names: all that do not play a level (menus, map, shops, bosses, ending)

tools/playcheck.py plays with random pads and hardly gets into the menus; here they are. Compared, left out and spoiled (NATIVE_POISON) is the same as there: all of WRAM, VRAM, CGRAM, OAM and
SRAM but the stack page and $2C/$2D. A recording hands out one entry for each read of $4218, so C that asks the pads less often than the original gets out of step: that is a fault, too.
A recording ends at its last logic frame by itself: that it ran to its end says nothing but that it did not crash. tools/pclockstep.py --scenario makes the recordings."""
import argparse, glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from ccheck import only


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("names", nargs="*"); ap.add_argument("--exe", default="build/pc/dkc1_headless"); ap.add_argument("--only"); ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--every", type=int, default=5, help="a fingerprint every so many logic frames (default 5; 1 = every frame)")
    a = ap.parse_args()
    os.chdir(game.DIR)
    files = ["build/lockstep/%s.replay" % n for n in a.names] or [f for f in glob.glob("build/lockstep/*.replay") if not re.match(r"(room|level|random|bus_)", os.path.basename(f))]
    # bus_*: no play of the game but the code of our own that tools/check_bus.py puts into memory. It reads the beam ($213C, $213F), and C is charged less time than the original's code, so 3 of its results
    # differ here (seen 2026-12-25: $180D, $186F, $1870, else only the dead stack). Its comparison is the one with Mesen2, with console timing.
    missing = [f for f in files if not os.path.exists(f)]
    if missing or not files: sys.exit("no such recording: %s" % (" ".join(missing) or "build/lockstep is empty"))
    files.sort(key=os.path.getsize, reverse=True)                       # the longest first

    def one(f):
        out, name = [], os.path.basename(f)[:-7]
        for native in "01":
            env = dict(os.environ, HASH_EVERY=str(a.every), NATIVE=native, NATIVE_POISON="1")
            if a.only: env["NATIVE_ONLY"] = only(a.only)
            try: p = game.run_limited([a.exe, "--enhanced", game.ROM, f], 400, env=env, capture_output=True, text=True, errors="replace")
            except subprocess.TimeoutExpired: return name, 0, "time limit (NATIVE=%s)" % native
            if p.returncode: return name, 0, "NATIVE=%s: exit %d %s" % (native, p.returncode, p.stderr.strip()[-300:])
            out.append([l for l in p.stdout.splitlines() if l.startswith("LS ")])
        for x, y in zip(*out):
            if x != y: return name, 0, "first difference at logic frame %s: %s | %s" % (x.split()[1], x, y)
        if len(out[0]) != len(out[1]): return name, 0, "%d fingerprints without the C, %d with it" % (len(out[0]), len(out[1]))
        if len(out[0]) < 100 or len(out[0][0].split()) != 9: return name, 0, "only %d fingerprints, or not of all memory" % len(out[0])
        return name, len(out[0]), ""
    bad = total = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, n, err in ex.map(one, files):
            total += n
            if err: bad += 1; print("FAIL %s: %s" % (name, err), flush=True)
    print("%d of %d recordings identical, %d fingerprints" % (len(files) - bad, len(files), total))
    sys.exit(bad != 0)


if __name__ == "__main__":
    main()
