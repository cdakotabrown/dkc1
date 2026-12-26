#!/usr/bin/env python3
"""The runner (test.py beside this file) against invented checks: does each get the word it must get, is nothing left running, does the exit code say it?

  selftest.py [--out FOLDER]        (normally build/selftest)   last line: selftest: n of n as they should be. About half a minute, one process at a time, no ROM, no emulator, nothing of any game.

This file is the script, the list that the runner reads (--tests selftest.py), and what the invented checks run (`selftest.py do ...`)."""
import json, os, re, subprocess, sys, time
ME = os.path.abspath(__file__)

# ---- the list
OUT, EMULATOR, SLOTS = "build/selftest", "tools", ("SELFTEST_SLOTS", 1, "/tmp/selftest-slot-%d-%d")
QUIET = [float(x) for x in os.environ.get("SELFTEST_QUIET", "-1,-1").split(",")]          # -1: every computer is busy; 1000000: none is
ENV_DROP = ["SEED"]
# name -> what the line must be: word, what it must contain; for the form "short" on a busy computer. `quiet`: the word on a quiet one
EXPECT = {
    "good": ("PASS", "3 of 3 plays identical, 12 fingerprints"), "zero": ("FAIL", "compared nothing (0 fingerprints)"), "no-number": ("FAIL", "compared nothing"),
    "exit": ("FAIL", "exit 1: 3 of 3 plays identical"), "form": ("FAIL", "not what was asked for"), "crash": ("FAIL", "ZeroDivisionError"), "hang": ("FAIL", "time (limit 2 s)"),
    "stubborn": ("FAIL", "time (limit 2 s)"), "left-behind": ("PASS", "1 thing"), "no-command": ("FAIL", "test.py itself"), "missing-file": ("SKIP", "no build/selftest/no such recording (make it)"),
    "own-rule": ("PASS", "0 FAIL, 3 NODATA"), "environment": ("PASS", "SEED None"), "writer1": ("PASS", "1 thing"), "writer2": ("PASS", "1 thing"),
    "time-good": ("PASS", "0 gaps"), "time-late": ("NOT JUDGED", "load too high: try 3"), "time-stands": ("FAIL", "much too late 0 times"), "time-broke": ("FAIL", "the test itself"),
    "time-hang": ("FAIL", "time (limit 2 s)"), "time-second": ("PASS", "try 2"),
    "known-so": ("KNOWN", "the bridge"), "known-gone": ("FAIL", "no longer the known failure"), "known-told": ("KNOWN", "not run: takes an hour"),
}


def checks(o):
    C, P, n = T.Check, T.PY, (r"(\d+) thing", "things")
    def do(name, *what, limit=60, count=n, **k): return C(name, [P, ME, "do", *what], limit, count=count, program=False, **k)
    prints = (r", (\d+) fingerprints", "fingerprints")
    late = dict(real=True, stands=T.timed_failure_stands)
    return [
        do("good", "say", "3 of 3 plays identical, 12 fingerprints", count=prints, want=T.same(3)), do("zero", "say", "3 of 3 plays identical, 0 fingerprints", count=prints, want=T.same(3)),
        do("no-number", "say", "all equal", count=prints), do("exit", "say", "3 of 3 plays identical, 12 fingerprints", "1", count=prints), do("form", "say", "2 of 2 plays identical, 9 fingerprints", count=prints, want=T.same(3)),
        do("crash", "crash"), do("hang", "hang", limit=2), do("stubborn", "stubborn", limit=2), do("left-behind", "leave"), C("no-command", ["./no-such-command"], 9, uncounted="-", program=False, env={"PATH": "/nowhere"}),
        do("missing-file", "say", "1 thing", needs=["build/selftest/no such recording"]),
        do("own-rule", "say", "x: 2 PASS, 0 FAIL, 3 NODATA; 5 things", "1", ok=lambda rc, line: "0 FAIL" in line), do("environment", "seed"),
        do("writer1", "alone", o.out, writes=["file"]), do("writer2", "alone", o.out, reads=["*"]),
        do("time-good", "say", "ok     sound   5.0 s  0 gaps, 1 thing", **late), do("time-late", "say", "FAILED pace   5.0 s  59.1 a second, much too late 4 times; 1 thing", "1", **late),
        do("time-stands", "say", "FAILED pace   5.0 s  58.4 a second, much too late 0 times; 1 thing", "1", **late), do("time-broke", "say", "FAILED pace   5.0 s  the test itself: KeyError; 1 thing", "1", **late),
        do("time-hang", "hang", limit=2, **late), do("time-second", "second", o.out, **late),
        do("known-so", "say", "FAIL at 7, 1 thing", "1", ok=lambda rc, line: rc == 1 and "FAIL at 7" in line, known="the bridge, docs/x.md"),
        do("known-gone", "say", "all equal, 1 thing", ok=lambda rc, line: rc == 1 and "FAIL at 7" in line, known="the bridge, docs/x.md"), C("known-told", "", 9, uncounted="-", program=False, known="takes an hour"),
    ]


HINTS = [("no such", "make it")]


# ---- what the invented checks do
def do(what, *a):
    if what == "say": print(a[0]); return int(a[1]) if len(a) > 1 else 0
    if what == "crash": return 1 / 0
    if what in ("hang", "stubborn"):                                   # with a child that hangs, too, and in the second case ignores the first signal
        if what == "stubborn": import signal; signal.signal(signal.SIGTERM, signal.SIG_IGN)
        if not a: subprocess.Popen([sys.executable, ME, "do", what, "child"])
        time.sleep(600)
    if what == "leave": subprocess.Popen([sys.executable, ME, "do", "hang", "child"]); print("1 thing"); return 0
    if what == "seed": print("SEED %s, 1 thing" % os.environ.get("SEED")); return 0
    if what == "alone":                                                # two that must not run together
        f = os.path.join(a[0], "alone")
        if os.path.exists(f): print("the other one is running, 1 thing"); return 1
        open(f, "w").close(); time.sleep(1); os.remove(f); print("1 thing"); return 0
    if what == "second":                                               # late in the first try only
        f = os.path.join(a[0], "second")
        if os.path.exists(f): os.remove(f); print("ok     pace   5.0 s  60.1 a second, 1 thing"); return 0
        open(f, "w").close(); print("FAILED pace   5.0 s  59.1 a second, much too late 2 times; 1 thing"); return 1


# ---- the script
def left():
    found = []
    for p in os.listdir("/proc"):
        try:
            if p.isdigit() and ME in open("/proc/%s/cmdline" % p).read().split("\0") and " do " in open("/proc/%s/cmdline" % p).read().replace("\0", " "): found.append(p)
        except OSError: pass
    return found


def root():
    d = os.path.dirname(ME)
    while not os.path.exists(os.path.join(d, "Makefile")) and os.path.dirname(d) != d: d = os.path.dirname(d)
    return d


def main():
    out = sys.argv[sys.argv.index("--out") + 1] if "--out" in sys.argv else os.path.join(root(), OUT)
    good = bad = 0
    def must(what, holds, said=""):
        nonlocal good, bad
        good, bad = good + bool(holds), bad + (not holds)
        print("%-4s %s%s" % ("ok" if holds else "BAD", what, "" if holds else ": " + str(said)[:300]), flush=True)
    def runner(quiet, *more):
        p = subprocess.run([sys.executable, os.path.join(os.path.dirname(ME), "test.py"), "--tests", ME, "--out", out, "--jobs", "2", "--patience", "1", "--quiet-wait", "0", *more],
                           capture_output=True, text=True, env=dict(os.environ, SELFTEST_QUIET=quiet, SEED="7"))
        try: r = json.load(open(os.path.join(out, "only" if "--only" in more else "short", "results.json")))
        except (OSError, ValueError): sys.exit("selftest: the runner left no results: " + p.stdout[-300:] + p.stderr[-600:])
        return p, {c["name"]: c for c in r["checks"]}
    busy = "-1,-1"
    p, got = runner(busy)
    for name, (word, words) in EXPECT.items(): must("%s: %s" % (name, word), name in got and got[name]["word"] == word and words in got[name]["said"], got.get(name, "no line"))
    must("no line without an expectation", set(got) == set(EXPECT), set(got) ^ set(EXPECT))
    must("exit code 1 with a FAIL", p.returncode == 1, p.returncode)
    must("nothing is left running", not left(), left())
    p, got = runner("1000000,1000000", "--only", "time-late")
    must("the same late test on a quiet computer is FAIL, exit code 1", got["time-late"]["word"] == "FAIL" and p.returncode == 1, got)
    for name, code in (("good", 0), ("missing-file", 3), ("time-late", 3)): p, got = runner(busy, "--only", name); must("%s alone: exit code %d" % (name, code), p.returncode == code, p.returncode)
    must("an unknown name: exit code 2", runner(busy, "--only", "nothing")[0].returncode == 2)
    p, got = runner(busy, "--only", "good", "--patience", "3")
    must("a tool through the patient start gives the same line", got["good"]["said"] == EXPECT["good"][1] and p.returncode == 0, got)
    p, got = runner(busy, "--only", "known-so,known-told")
    must("known failures alone: exit code 0, none counted as PASS", p.returncode == 0 and " 0 PASS" in p.stdout and " 2 KNOWN" in p.stdout, p.stdout)
    p, got = runner(busy, "--only", "good,exit,writer1", "--jobs", "1", "--minutes", "0.000000001")
    must("no time left: nothing starts, each is named, exit code 3", p.returncode == 3 and all(g["word"] == "NOT REACHED" for g in got.values()) and set(re.findall(r"^not reached: (.*)$", p.stdout, re.M)[0].split()) == {"good", "exit", "writer1"}, p.stdout)
    q = subprocess.Popen([sys.executable, os.path.join(os.path.dirname(ME), "test.py"), "--tests", ME, "--out", out, "--jobs", "1", "--patience", "9", "--only", "good,hang,crash"], stdout=subprocess.PIPE, text=True, env=dict(os.environ, SELFTEST_QUIET=busy))
    said = ""
    for line in q.stdout:
        said += line
        if line.startswith("good"): time.sleep(1.5); q.terminate(); break
    said += q.stdout.read(); q.wait()
    got = {c["name"]: c["word"] for c in json.load(open(os.path.join(out, "only", "results.json")))["checks"]}
    must("stopped: what was reached stands, the rest is NOT REACHED, no false FAIL", got.get("good") == "PASS" and "NOT REACHED" in got.values() and got.get("hang") == "NOT REACHED" and "hang" + " " * 15 + "FAIL" not in said, (got, said))
    must("stopped: nothing is left running", not left(), left())
    print("selftest: %d of %d as they should be" % (good, good + bad))
    return bad > 0


if __name__ == "__main__": sys.exit(do(*sys.argv[2:]) if sys.argv[1:2] == ["do"] else main())
