#!/usr/bin/env python3
"""Compares the readable C (c/) with the original's code while the game is played: pc/src/native.c does it, this starts the runs and adds up.

  tools/ccheck.py <area, file or routine> [--exe build/pc/dkc1_headless] [--levels 3,10 | --levels all | spread] [--seeds 1-2] [--frames 2500]
                  [--fuzz 8] [--samples 400] [--force 10] [--jobs 3] [-v]

"spread" (default): the attract mode and 12 levels of different kinds. One line for each routine:
  PASS     at least one real call compared and at least one that changed memory or hardware, no difference
  FAIL     a difference: the first ones are printed (original/C)
  FORCED   never met in these runs, but compared in invented calls on real memory (--force n: routines met less than n times); most of them must not
           have been "impossible". Better than nothing, and worth a scenario that gets there
  WEAK     compared, but nothing was ever changed by it in any call (right for pure functions: look at the results it names)
  NODATA   never called in these runs, or cannot be checked (waits, does not return): not a pass
"NOT COMPARED: the original does not come back": calls that end the level or wait for a frame inside. They are counted, never hidden; the other calls of the
routine are compared as usual, after 8 of them it is given up for that run. A routine that has only such calls is a FAIL.
At the end of a line: how many of the routine's own instructions the comparisons have run in the original, and (-v) where the others are.
What was not run is not compared: more levels, seeds, --fuzz, or a scenario that gets there.
"limits met exactly": of the cmp, cpx and cpy that ran, those where the number was once equal to what it is compared with. Since 2026-12-24 20:40 also sbc and adc with a branch on sign or carry behind them (the result was once 0). "< 8" for "<= 8" in the C shows only there; -v names the others.
Exit code 1 unless every routine is PASS, WEAK or FORCED."""
import argparse, collections, fnmatch, json, os, re, subprocess, sys, tempfile, glob
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from cover import LEVELS

def only(what):
    """An area (cfg/owners.txt) means all its files in c/; anything else is the name of a file or a routine. Commas between several."""
    items = []
    for w in what.split(","):
        own = [p for l in open(os.path.join(game.ROOT, "cfg/owners.txt")) for f in [l.split("#")[0].split()] if f and f[0] == w for p in f[1:]]
        mine = [os.path.basename(p)[:-2] for p in own if p.startswith("c/") and p.endswith(".c")]
        items += mine or [w]
    return ",".join(items)


SPREAD = [1, 7, 12, 22, 30, 48, 60, 78, 94, 110, 150, 200]      # until docs/levels.md says which kinds there are


class Extent:
    """The instructions of a routine: all that can be reached from its start without entering another routine."""
    def __init__(self):
        from disasm import OPS
        self.rom = open(os.path.join(game.DIR, game.ROM), "rb").read()
        self.size = {i[0]: i[1] for i in json.load(open(os.path.join(game.ROOT, "build/disasm.json")))["insns"]}
        self.ops = OPS

    def of(self, addr):
        todo, seen = [addr & 0x3FFFFF], set()
        while todo:
            o = todo.pop()
            while o in self.size and o not in seen:
                seen.add(o)
                name, mode = self.ops[self.rom[o]][:2]
                n = self.size[o]
                v = int.from_bytes(self.rom[o + 1:o + n], "little")
                if mode == "rel8": todo.append(o + n + ((v ^ 0x80) - 0x80))
                if mode == "rel16" and name == "brl": todo.append(o & ~0xFFFF | (o + n + v) & 0xFFFF)
                if name == "jmp" and mode == "abs": todo.append(o & ~0xFFFF | v)
                if name in ("bra", "brl", "jmp", "jml", "rts", "rtl", "rti", "stp"): break
                o += n
        return seen


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("what"); ap.add_argument("--exe", default="build/pc/dkc1_headless"); ap.add_argument("--levels", default="spread")
    ap.add_argument("--seeds", default="1"); ap.add_argument("--frames", type=int, default=2500); ap.add_argument("--fuzz", type=int, default=8)
    ap.add_argument("--force", type=int, default=20)
    ap.add_argument("--samples", type=int, default=400); ap.add_argument("--jobs", type=int, default=3); ap.add_argument("-v", action="store_true")
    ap.add_argument("--replays", default="", help="scenarios of cfg/scenarios.json instead of levels (both: name --levels, too); tools/pclockstep.py --scenario makes the replays in build/lockstep/")
    ap.add_argument("--seconds", type=float, default=1, help="work for the invented calls of each routine and run, as much as takes about so long; counted in instructions, so that a run can be repeated exactly")
    ap.add_argument("--timeout", type=int, default=600, help="seconds of computing for each run, not of the clock")
    ap.add_argument("--sweep", action="store_true", help="also slides the Kongs pixel by pixel past the object (limits on calculated distances); slow, for one file or a few routines")
    ap.add_argument("--cover", help="adds what ran to this file (4 MiB, a byte for each ROM address, 8 = ran in a comparison that counted), for tools/left.py or for sums over several runs: also counts what lies behind jump tables, which the line of a routine does not")
    a = ap.parse_args()
    lo, _, hi = a.seeds.partition("-")
    names = "" if a.what == "all" else only(a.what)
    levels = LEVELS if a.levels == "all" else SPREAD if a.levels == "spread" else [int(x) for x in a.levels.split(",") if x]
    if not names: sys.exit("ccheck: no area, file or routine is called %s" % a.what)
    base = dict(NATIVE="check", NATIVE_ONLY=names, NATIVE_FUZZ=str(a.fuzz), NATIVE_SAMPLES=str(a.samples), NATIVE_FORCE=str(a.force), NATIVE_SECONDS=str(a.seconds), **({"NATIVE_SWEEP": "1"} if a.sweep else {}))
    if a.what == "all": del base["NATIVE_ONLY"]
    jobs = [("attract", dict(base, FRAMES="5000"))] if a.levels in ("spread", "all") else []
    jobs += [("level %d seed %d" % (l, s), dict(base, FRAMES=str(a.frames), LEVEL=str(l), SEED=str(s), RIGHT="1", NATIVE_SEED=str(s * 1000 + l)))
             for s in range(int(lo), int(hi or lo) + 1) for l in levels]
    if a.replays:
        if not any(x.split("=")[0] == "--levels" for x in sys.argv): jobs = []
        want = a.replays.split(",")
        if a.replays == "all": want = sorted(n[:-9] for n in os.listdir("build/lockstep") if n.endswith("_1.replay") and not n.startswith("level"))
        for i, r in enumerate(want):
            path = os.path.join(game.ROOT, "build/lockstep/%s_1.replay" % r.replace(":", "_"))
            if not os.path.exists(path): sys.exit("ccheck: no replay of %s: run tools/pclockstep.py --scenario %s first" % (r, r))
            jobs.append(("replay " + r, dict(base, NATIVE_SEED=str(i + 1)), path))

    code = bytearray(0x400000)                              # where instructions begin, from the listing: invented calls in which the original runs anything else are impossible
    for f in glob.glob(os.path.join(game.ROOT, "src/bank*.s")):
        for m in re.finditer(r"^\s+(?!\.)\S.*; ([0-9A-F]{6})\b", open(f).read(), re.M): code[int(m.group(1), 16) & 0x3FFFFF] = 1
    if sum(code) < 50000: sys.exit("ccheck: src/ is not there or not complete (%d instructions): make disasm" % sum(code))
    codefile = tempfile.NamedTemporaryFile(dir=os.path.join(game.ROOT, "build"), prefix="ccode"); codefile.write(code); codefile.flush()
    base["NATIVE_CODE"] = codefile.name
    for j in jobs: j[1]["NATIVE_CODE"] = codefile.name

    cover = [0]

    def run(j):
        try:
            with tempfile.NamedTemporaryFile(dir=os.path.join(game.ROOT, "build"), prefix="ccov") as f:
                p = game.run_limited([os.path.join(game.ROOT, a.exe), "--enhanced", os.path.join(game.DIR, game.ROM), *j[2:]], a.timeout, env=dict(os.environ, NATIVE_COVER=f.name, **j[1]), capture_output=True, text=True)
                f.seek(0); c = f.read()
            if c: cover[0] |= int.from_bytes(c, "little")
            return j[0], p.stdout, p.stderr.strip(), p.returncode
        except subprocess.TimeoutExpired:
            return j[0], "", "time limit", -1
    tot, order, shown, broken, nocheck, timeup = collections.defaultdict(lambda: [0] * 8), {}, collections.Counter(), [], set(), set()
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, out, err, rc in ex.map(run, jobs):
            if rc: broken.append("%s: exit %d %s" % (name, rc, err[-300:]))
            lines = out.splitlines()
            if name.startswith("replay") and not any(l.startswith("LS ") for l in lines): broken.append(name + ": no logic frame was run")
            for i, l in enumerate(lines):
                if l.startswith("NOTCODE"): print("  %s (%s)" % (l[:300], name))
                if l.startswith("NOTBACK") and shown[l.split()[1] + " lost"] < 2: shown[l.split()[1] + " lost"] += 1; print("  %s (%s)" % (l[:300], name))
                if (l.startswith("WHY ") and os.environ.get("NATIVE_WHY")) or (l.startswith("STATE ") and os.environ.get("NATIVE_STATE")): print("  %s (%s)" % (l[:2000], name))
                if l.startswith("NFAIL"):
                    k = l.split()[1]; shown[k] += 1
                    if shown[k] <= 3 or os.environ.get("NATIVE_ALLFAILS"): print("  %s\n    %s\n    (%s)" % (l[:900], lines[i + 1].strip() if i + 1 < len(lines) else "", name))
                m = re.match(r"NATIVE (\w+) (\w+) \$(\w+) calls (\d+) checked (\d+) changed (\d+) fuzzed (\d+) impossible (\d+) fails (\d+) forced (\d+)(?: lost (\d+))?(.*)", l)
                if not m or (names and not any(fnmatch.fnmatch(m.group(1), n) or m.group(2) == n for n in names.split(","))): continue
                k = (m.group(1), m.group(3), m.group(2)); t = tot[k]
                for n in range(8): t[n] += int(m.group(4 + n) or 0)
                if "NOCHECK" in m.group(12): nocheck.add(k)
                if "TIMEUP" in m.group(12): timeup.add(k)
    if a.cover:
        import fcntl
        with open(a.cover, "a+b") as f:                     # several ccheck at once may add to the same file
            fcntl.flock(f, fcntl.LOCK_EX); f.seek(0); old = f.read(); new = cover[0] | int.from_bytes(old, "little")
            f.truncate(0); f.write(new.to_bytes(0x400000, "little"))
    count = collections.Counter()
    ran = cover[0].to_bytes(0x400000, "little")
    done = 8 if any(c & 8 for c in ran) else 1              # 8: ran in a comparison that counted
    if done == 1: print("a program from before 2026-12-24 17:00: instructions of runs that broke an ASSUME are counted as run, and limits are not counted")
    ext, all_n, all_ran, all_lim, all_met = Extent(), 0, 0, 0, 0
    for k in sorted(tot):
        calls, checked, changed, fuzzed, impossible, fails, forced, lost = tot[k]
        # NOTBACK: every call of the game left the routine for good (it starts the game anew, or ends the frame), and too few invented calls could be compared. That is no
        # difference; it is no comparison either: it counts with NODATA (exit 1), and its line is always printed. Until 2026-12-25 it was a FAIL.
        r = "FAIL" if fails else "FORCED" if not checked and fuzzed - impossible >= 10 and changed else ("NOTBACK" if lost else "NODATA") if not checked else "PASS" if changed else "WEAK"
        count["NODATA" if r == "NOTBACK" else r] += 1; count["notback"] += r == "NOTBACK"
        own = ext.of(int(k[1], 16)); open_ = sorted(o for o in own if not ran[o] & done); all_n += len(own); all_ran += len(own) - len(open_)
        lim = [o for o in own if ran[o] & 2]; miss = sorted(o for o in lim if not ran[o] & 4); all_lim += len(lim); all_met += len(lim) - len(miss)
        if a.v or r != "PASS" or open_ or lost:
            print("%-6s %s $%s %s: %d calls, %d compared, %d changed something, %d with invented values (%d impossible), %d differences, %d forced%s"
                  % (r, k[0], k[1], k[2], calls, checked, changed, fuzzed, impossible, fails, forced, (", %d NOT COMPARED: the original does not come back from them" % lost if lost else "") + (" NOCHECK" if k in nocheck else "") + (" (time for invented calls used up: --seconds)" if k in timeup else "")) + " | %d of %d instructions" % (len(own) - len(open_), len(own))
                  + ("" if not a.v or not open_ else ", not: " + " ".join("%04X" % (o & 0xFFFF) for o in open_[:40]))
                  + ("" if not a.v or not miss else " | limits not met exactly: " + " ".join("%04X" % (o & 0xFFFF) for o in miss[:40])))
    print("files: " + " ".join("%s.c (%d)" % f for f in sorted(collections.Counter(k[0] for k in tot).items())))
    for b in broken: print("RUN BROKEN " + b)
    print("%s: %d PASS, %d FORCED, %d WEAK, %d FAIL, %d NODATA of %d routines; %d runs, %d broken; %d comparisons; %d of %d instructions run; %d of %d limits met exactly" % (a.what, count["PASS"], count["FORCED"], count["WEAK"], count["FAIL"], count["NODATA"],
          len(tot), len(jobs), len(broken), sum(t[1] + t[3] - t[4] for t in tot.values()), all_ran, all_n, all_met, all_lim)
          + ("; %d of the NODATA never come back (NOTBACK: the recordings are their test)" % count["notback"] if count["notback"] else ""))
    sys.exit(1 if count["FAIL"] or count["NODATA"] or broken or not tot else 0)


if __name__ == "__main__":
    main()
