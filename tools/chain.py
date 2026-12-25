#!/usr/bin/env python3
"""Mesen2's recorded logs (build/lockstep/*.log) against the program with the readable C in place. The program refuses C under --parity (C takes no console time), so it is a chain of three links:

  tools/chain.py [EXE] [name-regex] [--jobs 2] [--out build/chain]        EXE: default build/tests/dkc1_headless, what `make test` builds from the published files

  1. Mesen's log == EXE --parity (the translated code): all memory after each logic frame and the beam (tools/pclockstep.py compare; no Mesen is started);
  2. EXE --parity == EXE --enhanced, both the translated code: the fingerprint of every logic frame (HASH_EVERY=1: all of WRAM, VRAM, CGRAM, OAM, SRAM but page 1 and $2C/$2D).
     CGRAM and OAM may differ and are counted: the fingerprint is taken when the logic is done, in --parity in the middle of the picture, where HDMA has written colours;
  3. EXE --enhanced == EXE --enhanced NATIVE=1 (all published C; NATIVE_ONLY of the environment narrows it): the same fingerprints, every logic frame, all fields.
Taken is the newest log of each scenario and seed that is younger than --since (older ones asked Mesen for another list of waits, probably). The regex is for the scenario's word: "cranky|world", "travel".
One line a log in <out>/chain.txt (appended), the ones that do not hold on the screen too. Stop: make the file <out>/stop. Exit code 1 unless all links hold in all logs, or if there is no log."""
import argparse, glob, os, re, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pclockstep as P, mesen, game
ROOT = game.ROOT

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("exe", nargs="?", default=os.path.join(ROOT, "build/tests/dkc1_headless")); ap.add_argument("rx", nargs="?", default="."); ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--out", default=os.path.join(ROOT, "build/chain")); ap.add_argument("--since", default="2026-12-24 13:36:30", help="logs older than this are not taken (the default is the time the area frames used; probably the last change of the list of waits, build/logic_done.json)")
    o = ap.parse_args(); exe, rx, jobs, OUT = os.path.abspath(o.exe), o.rx, o.jobs, os.path.abspath(o.out); os.makedirs(OUT, exist_ok=True)
    if not os.path.exists(exe): sys.exit("chain: no program %s" % o.exe)
    class First(Exception): pass
    def nomesen(sc, seed, frames, extra=None): raise First("first difference at logic frame %s" % (extra or {}).get("DUMP_AT"))
    P.original = nomesen
    since = time.mktime(time.strptime(o.since, "%Y-%m-%d %H:%M:%S")); todo = {}
    for f in sorted(glob.glob(P.LOGS + "/*.log"), key=os.path.getmtime):
        m = re.match(r"([a-z]+)(\d*)_(\d+)_(\d+)_[0-9a-f]+\.log$", os.path.basename(f))
        if not m or os.path.getmtime(f) < since: continue
        kind, num, seed, frames = m.group(1), m.group(2), int(m.group(3)), int(m.group(4)); t = open(f, errors="replace").read()
        if "CUTOFF" in t.splitlines(): continue
        parts = re.split(r"^ROOM (\d+)\n", t, flags=re.M)
        for n, x in ([(num, t)] if len(parts) == 1 else [(n, parts[0] + b) for n, b in zip(parts[1::2], parts[2::2])]):
            steps = "STEPS DONE" in x or "STEPFAIL" in x
            if steps and "STEPS DONE" not in x or "DUMP " in x: continue
            sc = kind + (":" + n if n else "")
            try: P.settings(sc)
            except Exception: continue
            todo[sc, seed] = (frames, x)
    rom = os.path.join(mesen.game.DIR, mesen.game.ROM)
    def prints(mode, replay, env):
        p = game.run_limited(["nice", exe, mode, rom, replay], 600, env=dict(os.environ, HASH_EVERY="1", **env), capture_output=True, text=True, errors="replace")
        return [l for l in p.stdout.splitlines() if l.startswith("LS ")], p.returncode, p.stderr.strip()[-200:]
    def one(item):
        (sc, seed), (frames, x) = item
        if os.path.exists(os.path.join(OUT, "stop")): return None
        head = "%-14s seed %d: " % (sc, seed)
        try: ok, msg = P.compare(sc, seed, frames, "", exe, log=x)
        except First as e: ok, msg = False, "FAIL %s" % e
        except Exception as e: ok, msg = False, "FAIL could not be compared: %r" % (e,)
        link1 = "Mesen == translated: " + (re.sub(r"^.*?seed \d+: ", "", msg).split(" | reached")[0][:160])
        replay = os.path.join(P.LOGS, "%s_%d.replay" % (sc.replace(":", ""), seed))
        try:
            a, rc1, e1 = prints("--parity", replay, {"NATIVE": "0"}); e, rc0, e0 = prints("--enhanced", replay, {"NATIVE": "0"}); b, rc2, e2 = prints("--enhanced", replay, {"NATIVE": "1", "NATIVE_POISON": "1"})
        except subprocess.TimeoutExpired: return False, head + link1 + " | FAIL time limit"
        if rc1 or rc0 or rc2: return False, head + link1 + " | FAIL exit %d/%d/%d %s %s %s" % (rc1, rc0, rc2, e1, e0, e2)
        # 2a: the translated code with the console's timing and without it. The fingerprint is taken when the logic is done: in --parity that is in the middle of the picture, in
        # --enhanced before it. Colours that HDMA writes line by line, and the sprites of the one frame after a stack at $02FE, are therefore sampled at another moment.
        FIELDS = ["page 0", "WRAM $0200-$1FFF", "WRAM $2000-", "VRAM", "CGRAM", "OAM", "SRAM"]; n = {}
        for p, q in zip(a, e):
            if p != q:
                for i, (u, v) in enumerate(zip(p.split()[2:], q.split()[2:])):
                    if u != v: n[FIELDS[i]] = n.get(FIELDS[i], 0) + 1
        ok2a = len(a) == len(e) and len(a) >= 100 and not set(n) - {"CGRAM", "OAM"}
        link2a = ("OK" if ok2a else "FAIL") + " %d/%d fingerprints" % (len(a), len(e)) + ("; frames that differ: " + ", ".join("%s %d" % kv for kv in n.items()) if n else ", all identical")
        bad = next((i for i, (p, q) in enumerate(zip(e, b)) if p != q), None)
        if bad is not None: ok2, link2 = False, "FAIL first difference at logic frame %s: %s | %s" % (e[bad].split()[1], e[bad], b[bad])
        elif len(e) != len(b) or len(e) < 100: ok2, link2 = False, "FAIL %d fingerprints without the C, %d with it" % (len(e), len(b))
        else: ok2, link2 = True, "OK %d fingerprints identical" % len(e)
        return ok and ok2a and ok2, head + link1 + " | parity == enhanced: " + link2a + " | translated == C, every frame: " + link2
    items = [i for i in todo.items() if re.match(rx, i[0][0])]
    out = open(os.path.join(OUT, "chain.txt"), "a"); good = bad = 0
    out.write("# %s %s NATIVE_ONLY=%s, %d logs\n" % (os.path.relpath(exe, ROOT), time.strftime("%Y-%m-%d %H:%M"), os.environ.get("NATIVE_ONLY"), len(items)))
    with ThreadPoolExecutor(jobs) as ex:
        for r in ex.map(one, items):
            if r is None: continue
            good += r[0]; bad += not r[0]; out.write(r[1] + "\n"); out.flush()
            if not r[0]: print(r[1][:600], flush=True)
    line = "%d logs: all links hold in %d, not in %d" % (good + bad, good, bad)
    if good + bad < len(items): line += "; stopped before %d more" % (len(items) - good - bad)
    out.write(line + "\n"); print(line)
    return 0 if good and good == len(items) else 1

if __name__ == "__main__":
    sys.exit(main())
