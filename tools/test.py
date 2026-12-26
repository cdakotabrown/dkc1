#!/usr/bin/env python3
# One runner for several projects. Ground: tools/test.py of the first of them; from tools/check_all.py of its sister (whose runner came from umihara-kawase, commit b417c6f, MIT,
# licences/umihara-kawase.txt): the count of compared things, patience, the tests of real time, results.json, the longest first, the origin of a program that was not built here.
"""Runs every check that the project's list names, one line for each result. The list is the file tests_<project>.py beside this one (or --tests FILE); nothing of one project is in here.

  test.py [--long | --form NAME] [--only name,...] [--jobs N] [--list]
  test.py --program FOLDER --only ...     the checks with the programs of FOLDER as they are (a copy with a planted fault); nothing is built
  selftest.py                             this runner against invented checks that pass, fail, hang, compare nothing, lack a file, measure time on a busy computer
Options of the list itself (--help shows them) go to the list.

Each check is a command of its own, in a process group of its own, with a time limit that ends the whole group. The program is built first, by the list's build().

A line:  <name>  PASS|FAIL|SKIP|NOT JUDGED  <the check's own last line, as printed>  [<seconds> s, computing <seconds of processor time of the check and all it started>; <n> <things compared>]
  PASS        the command ended with 0 (or the list's own rule for this tool holds) AND its last line has the form and the numbers asked for AND the number of compared things in its
              output is not 0. A check without such a number says in the list why (`uncounted`); --list shows it
  FAIL        anything else: "compared nothing", "time (limit ...)", a crash, a missing program. The lines of its output that say why follow, and where all of it is
  SKIP        not run, with the reason: no ROM, no emulator, no emulator place free, a file that is not there
  NOT JUDGED  only for tests of real time (`real` in the list), see below: failed while others kept the computer busy; says nothing about the program
The last line sums up. Exit code: 0 every line is PASS; 1 a FAIL; 2 nothing was run; 3 no FAIL, but a SKIP or NOT JUDGED (neither is a pass); 130 interrupted.

Patience: a time limit is multiplied by 1 + twice the load for each processor when the check starts (rounded up, 10 at most; --patience N: always N). The clocks inside the project's Python
tools are stretched alike (their subprocess.run, and what the list's patient() does). Nothing but limits changes. --limit S: every limit is S seconds, not multiplied, to try the runner.
Side by side: --jobs, normally half of the idle processors, from 2 to 8, and 2 if less than 3000 MB of memory are free. The longest first, as measured last time. Checks with the same `lock`
never run together, nor a check that reads a file which another one writes.
Tests of real time run alone, one after the other, when all others are done and the load has had up to --quiet-wait seconds (120, once for all of them) to fall. One that fails is tried again,
twice at most (the list may say less); the line tells every try. If EVERY try failed while the computer was busy (load of the last minute above a quarter of the processors, or more than half of them wanted at some
moment), it is NOT JUDGED. It stays FAIL if one try failed on a quiet computer, if it hung, broke or said nothing, or if its own output shows that no load disturbed it (`stands` in the
list). One that passes on a busy computer has passed: load can only make it late.

Kept: the program is built in the output folder (--out, normally the list's OUT). In it <form>/, or only/ after a run with --only (so that it does not take the place of a whole run's): log/<name>.out
and .err; last.txt, the lines of the last run; results.json, the same for programs (tools/coverage.py); what the checks themselves keep there. One run at a time uses an output folder."""
import argparse, fcntl, glob, hashlib, importlib.util, json, math, os, re, runpy, shutil, signal, subprocess, sys, threading, time

ME = os.path.abspath(__file__)
HERE = os.path.dirname(ME)
QUIET = [0.25, 0.5]                                      # of the processors: load of the last minute; processes that want one at some moment. Above either: busy (a list may set its own)
CPUS = os.cpu_count() or 1


def find_root(start):
    d = os.path.abspath(start)
    while not (os.path.exists(os.path.join(d, "Makefile")) and os.path.isdir(os.path.join(d, "tools"))):
        if os.path.dirname(d) == d: sys.exit("test: no project (Makefile and tools/) above %s" % start)
        d = os.path.dirname(d)
    return d


ROOT = find_root(HERE)
PY = os.path.join(ROOT, ".venv/bin/python") if os.path.exists(os.path.join(ROOT, ".venv/bin/python")) else sys.executable


# ---- for the lists
class Check:
    """name, cmd: the command (a string is split at blanks), run in the project's folder; limit: seconds on a quiet computer.
    line: a pattern, which line of stdout is the result (the last one that fits; default the last line); a list: the last of each, for a check that ends with a second tool.
    want: the form that line must have. ok: a function of (exit code, line) instead of "exit code 0".
    count: (pattern, unit): the numbers in its group, summed over all of stdout, or the number of fits if it has no group; must not be 0. uncounted: why there is no such number.
    needs: files without which it is skipped. program: uses the built program. emulator: True, or "maybe" (only if a kept log is missing): waits for a place.
    lock: checks with the same word never run together. reads, writes: names of kept files ("*": all); nobody reads what another check is writing. width: processes it keeps busy.
    real: measures real time. tries: so often at most, if it fails (1 for a tool that tries again by itself). stands: function of its output -> True if a failure holds at any load. env: more for its environment. data: more for its record in results.json.
    fresh: files that the check adds to: removed before it starts. stretch=False: the tool knows CHECK_PATIENCE itself, its inner clocks are not stretched from outside.
    known: why this failure is known, and where it is written down: the check says whether the tool fails exactly so; its word is then KNOWN and not PASS. With an empty cmd it is only told, "not run"."""
    def __init__(self, name, cmd, limit, line=None, want=None, ok=None, count=None, uncounted="", needs=(), program=True, emulator=False, lock=None, reads=(), writes=(), width=1,
                 real=False, stands=None, env=None, data=None, fresh=(), stretch=True, tries=3, known=""):
        if not count and not uncounted: raise ValueError("check %s: neither `count` nor `uncounted`: how would one see that it compared nothing?" % name)
        self.name, self.cmd, self.limit = name, cmd.split() if isinstance(cmd, str) else [str(c) for c in cmd], limit
        self.line, self.want, self.ok, self.count, self.uncounted = line, want, ok, count, uncounted
        self.needs, self.program, self.emulator, self.lock, self.reads, self.writes, self.width = list(needs), program, emulator, lock, set(reads), set(writes), width
        self.real, self.stands, self.env, self.data = real, stands, env or {}, data or {}
        self.fresh, self.stretch, self.tries, self.known = fresh, stretch, tries, known
        if not self.cmd and not known and name: raise ValueError("check %s: no command" % name)


def same(n): return r"^%d of %d " % (n, n)               # "<n> of <n> ..." with the number that was asked for


def python_with(module):
    """the Python that has the module a tool needs: the project's, this one, or the system's"""
    return next((p for p in (PY, sys.executable, "python3") if not subprocess.run([p, "-c", "import " + module], stderr=subprocess.DEVNULL).returncode), PY)


def timed_failure_stands(text):
    """`stands` for tools that print "FAILED <test> <seconds> s <words>" and count what came "much too late <n> times": the failure holds if the test never measured (it broke or was over at
    once), or if it measured a wrong pace in which nothing came late: a load makes things late"""
    lines = re.findall(r"^FAILED +\w+ +([\d.]+) s +(.*)$", text, re.M)
    if not lines or any("the test itself" in words or float(seconds) < 3 for seconds, words in lines): return True
    late = [int(n) for _, words in lines for n in re.findall(r"much too late (\d+) times", words)]
    return bool(late) and not any(late)


def rom_from(src, out, rom, sha1, config, banks="bank*.s"):
    """a check of its own: every bank of a listing assembled anew (ca65, ld65 of tools/bin), without the Makefile's folders, and compared with the ROM byte for byte"""
    shutil.rmtree(out, ignore_errors=True); os.makedirs(out)
    files, objs = sorted(glob.glob(os.path.join(src, banks))), []
    if not files: sys.exit("rom: no listing in %s: make disasm" % src)
    for b in files:
        objs.append(os.path.join(out, os.path.basename(b)[:-2] + ".o"))
        p = subprocess.run([os.path.join(ROOT, "tools/bin/ca65"), "-I", src, "-g", "-o", objs[-1], b], capture_output=True, text=True)
        if p.returncode: sys.exit("rom: %s: %s" % (os.path.basename(b), p.stderr.strip()[-300:]))
    p = subprocess.run([os.path.join(ROOT, "tools/bin/ld65"), "-C", config, "-o", os.path.join(out, "game.sfc")] + objs, capture_output=True, text=True)
    if p.returncode: sys.exit("rom: ld65: " + p.stderr.strip()[-300:])
    mine, theirs, want = open(os.path.join(out, "game.sfc"), "rb").read(), open(rom, "rb").read(), open(sha1).read().split()[0]
    equal = sum(x == y for x, y in zip(mine, theirs)) if mine != theirs else len(theirs)
    good = hashlib.sha1(mine).hexdigest() == want and hashlib.sha1(theirs).hexdigest() == want
    first = next((i for i, (x, y) in enumerate(zip(mine, theirs)) if x != y), min(len(mine), len(theirs)))
    print("rom: %d of %d bytes equal, %d banks assembled anew; SHA-1 %s%s" % (equal, len(theirs), len(files), ("as " if good else "NOT as ") + os.path.relpath(sha1, ROOT),
                                                                              "" if mine == theirs else "; first difference at file offset $%06X; %d bytes built" % (first, len(mine))))
    return 0 if mine == theirs and good else 1


# ---- the list
def load_list(path):
    if not path:
        found = sorted(glob.glob(os.path.join(HERE, "tests_*.py")))
        mine = [f for f in found if os.path.basename(f) == "tests_%s.py" % os.path.basename(ROOT)]
        if len(mine) != 1 and len(found) != 1: sys.exit("test: which list? --tests FILE (%s)" % (" ".join(os.path.basename(f) for f in found) or "none beside test.py"))
        path = (mine or found)[0]
    spec = importlib.util.spec_from_file_location("the_list", path)
    m = importlib.util.module_from_spec(spec); m.T = sys.modules[__name__]
    sys.dont_write_bytecode = True
    spec.loader.exec_module(m)
    m.PATH = os.path.abspath(path)
    return m


def of(m, name, default=None): return getattr(m, name, default)


# ---- the computer
def busy_now():
    """-> load of the last minute, processes that want a processor at this moment (this one not counted)"""
    try: f = open("/proc/loadavg").read().split(); return float(f[0]), int(f[3].split("/")[0]) - 1
    except (OSError, IndexError, ValueError): return os.getloadavg()[0], 0


def patience_now(): return max(1, min(10, math.ceil(1 + 2 * busy_now()[0] / CPUS)))


def places():
    try: free = int(re.search(r"MemAvailable:\s+(\d+)", open("/proc/meminfo").read())[1]) // 1024
    except (OSError, TypeError): free = 0
    return 2 if free < 3000 else max(2, min(8, int(CPUS - busy_now()[0]) // 2))


class Watch(threading.Thread):
    """how busy the computer is while a test of time runs: the highest load, and the most processes that wanted a processor, other than the test's own"""
    def __init__(self, own=2):
        super().__init__(daemon=True); self.load, self.busy, self.own, self.done = busy_now()[0], 0, own, threading.Event()
    def run(self):
        while not self.done.wait(0.5):
            l, b = busy_now(); self.load, self.busy = max(self.load, l), max(self.busy, b - self.own)
    def end(self):
        self.done.set(); self.join(); self.load = max(self.load, busy_now()[0])
        return self.load > QUIET[0] * CPUS or self.busy > QUIET[1] * CPUS, "load %.1f, at most %d other busy processes, %d processors" % (self.load, max(self.busy, 0), CPUS)


def emulator_places(m):
    """places that are free, as the project's emulator script counts them: SLOTS = (variable with the number, usual number, file with %d for the user and %d for the place)"""
    var, usual, name = m.SLOTS
    n = 0
    for k in range(int(os.environ.get(var, usual))):
        try:
            with open(name % (os.getuid(), k), "a") as f: fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB); n += 1
        except OSError: pass
    return n


# ---- running
running, lock = {}, threading.Lock()


def alive(group):
    try: os.killpg(group, 0); return True
    except (ProcessLookupError, PermissionError): return False


def end_group(p):
    """ends the process and all it started -> "" or what is still there"""
    for sig, wait in ((signal.SIGTERM, 5), (signal.SIGKILL, 5)):
        try: os.killpg(p.pid, sig)
        except (ProcessLookupError, PermissionError): return ""
        end = time.time() + wait
        while time.time() < end:
            if p.returncode is None: reap(p)
            if not alive(p.pid): return ""
            time.sleep(0.05)
    return "processes of group %d are still there" % p.pid


def reap(p):
    """the end of the process, if it has come; its computing time with all it started and waited for"""
    pid, status, ru = os.wait4(p.pid, os.WNOHANG)
    if pid: p.returncode, p.cpu = os.waitstatus_to_exitcode(status), ru.ru_utime + ru.ru_stime
    return bool(pid)


def last(text, pattern=None):
    lines = [l.rstrip() for l in text.splitlines() if l.strip()]
    if pattern: lines = [l for l in lines if re.search(pattern, l)]
    return lines[-1] if lines else ""


def counted(c, text):
    if not c.count: return None
    r = re.compile(c.count[0], re.M)
    return sum(int(x) for x in r.findall(text)) if r.groups else len(r.findall(text))


def judge(c, rc, text, err):
    """-> word, line, things compared. PASS needs all of: the exit code (or the list's rule), the form asked for, something compared"""
    line = "; ".join(l for l in (last(text, p) for p in c.line) if l) if isinstance(c.line, list) else last(text, c.line)
    said, things = line or last(err) or "(no output)", counted(c, text)
    if not (c.ok(rc, line) if c.ok else rc == 0): return "FAIL", ("exit %d: " % rc if rc and not c.ok else "") + said, things
    if c.want and not re.search(c.want, line): return "FAIL", "the last line is not what was asked for (%s): %s" % (c.want, said), things
    if things == 0: return "FAIL", "compared nothing (0 %s): %s" % (c.count[1], said), things
    return "PASS", line, things


class Result:
    def __init__(self, word, line, secs=0, cpu=0, things=None, why=(), hung=False, text="", log=""):
        self.word, self.line, self.secs, self.cpu, self.things, self.why, self.hung, self.text, self.log = word, line, secs, cpu, things, why, hung, text, log
        self.patience, self.kind = 0, "check"


def run(m, c, o, env):
    patience = 1 if o.limit else o.patience or patience_now()
    limit, cmd = c.limit * patience, list(c.cmd)
    if patience > 1 and c.stretch and len(cmd) > 1 and "python" in os.path.basename(cmd[0]) and cmd[1].endswith(".py") and os.path.abspath(os.path.join(ROOT, cmd[1])) != ME:
        cmd = [cmd[0], ME, "--tests", m.PATH, "--patient", str(patience)] + cmd[1:]
    env = dict(env, CHECK_PATIENCE=str(patience), **{k: str(v) for k, v in c.env.items()})
    start, out, err = time.time(), os.path.join(o.log, c.name + ".out"), os.path.join(o.log, c.name + ".err")
    for f in c.fresh:
        if os.path.exists(os.path.join(ROOT, f)): os.remove(os.path.join(ROOT, f))
    with open(out, "w") as fo, open(err, "w") as fe:
        p = subprocess.Popen(["nice"] + cmd, cwd=ROOT, stdout=fo, stderr=fe, stdin=subprocess.DEVNULL, env=env, start_new_session=True)
        p.cpu = 0.0
        with lock: running[p.pid] = p
        late = False
        while not reap(p):
            if time.time() - start > limit: late = True; break
            time.sleep(0.05)
        left = end_group(p)                                      # also what a finished check left behind
        with lock: del running[p.pid]
    secs, text, errors = time.time() - start, open(out, errors="replace").read(), open(err, errors="replace").read()
    word, line, things = judge(c, p.returncode if p.returncode is not None else -1, text, errors)
    if late: word, line = "FAIL", "time (limit %d s%s): %s" % (limit, "" if patience == 1 else " = %d x %d" % (c.limit, patience), last(text, c.line if isinstance(c.line, str) else None) or last(text) or last(errors) or "(no output)")
    if left: word, line = "FAIL", left + ": " + line
    why = []
    if word == "FAIL":
        why = [l for l in (text + "\n" + errors).splitlines() if re.search(r"FAIL|differ\b|differs|DIFF|rror|BROKEN|missing|Traceback", l) and not re.match(r"PASS|NODATA|FORCED|WEAK|THIN|ok\b|OK\b", l) and l.strip() not in line]
        why = sorted(dict.fromkeys(why), key=lambda l: not l.lstrip().startswith("FAIL"))[:6]        # what a tool calls a FAIL first, nothing twice
    if c.known and word == "PASS": word, line = "KNOWN", line + " (known: %s)" % c.known
    elif c.known: line = "no longer the known failure (%s): %s" % (c.known, line)
    r = Result(word, line, secs, p.cpu, things, why, late, text, os.path.relpath(out, ROOT)); r.patience = patience
    return r


def run_real(m, c, o, env, quiet):
    """a test of real time: alone, tried up to c.tries times"""
    until = quiet.setdefault("until", time.time() + o.quiet_wait)       # one wait for all of them: if the load is other people's it will not fall
    while busy_now()[0] > QUIET[0] * CPUS and time.time() < until: time.sleep(1)
    tries, excused = [], True
    while True:
        w = Watch(); w.start()
        r = run(m, c, o, env)
        high, how = w.end()
        r.line += " [%s]" % how
        tries.append(r)
        if r.word in ("PASS", "KNOWN"): break
        broke = r.hung or not r.text.strip() or bool(c.stands and c.stands(r.text))
        excused = excused and high and not broke
        if broke or len(tries) >= c.tries: break                       # what the load cannot explain is not tried again
    r.secs, r.cpu = sum(t.secs for t in tries), sum(t.cpu for t in tries)
    if len(tries) > 1: r.line = "try %d: %s; before: %s" % (len(tries), r.line, " / ".join(t.line[:200] for t in tries[:-1]))
    if r.word not in ("PASS", "KNOWN") and excused: r.word, r.line = "NOT JUDGED", "load too high: " + r.line
    return r


def skip_reason(m, c, wait):
    rom = of(m, "ROM")
    if rom and not os.path.exists(os.path.join(ROOT, rom)): return "no ROM (%s)" % rom
    for n in c.needs:
        if not glob.glob(os.path.join(ROOT, n)): return "no %s%s" % (n, next((" (%s)" % how for part, how in of(m, "HINTS", ()) if part in n), ""))
    if c.emulator:
        if not os.path.exists(os.path.join(ROOT, m.EMULATOR)): return "no emulator (tools/setup.sh)"
        end = time.time() + wait
        while not emulator_places(m):
            if time.time() > end: return "no emulator place free (waited %d s)" % wait
            time.sleep(2)
    return ""


# ---- the program: what it was built from
SOURCES = ("c/*.[ch]", "pc/src/*.[ch]")


def prints(base):
    return {os.path.relpath(p, base): hashlib.sha1(open(p, "rb").read()).hexdigest() for s in SOURCES for p in glob.glob(os.path.join(base, s))}


def differ(a, b, ignore): return sorted(f for f in a if f in b and a[f] != b[f] and not any(re.search(i, f) for i in ignore))


def origin(folder, names, published, ignore):
    """a program that was not built here: from which sources, and is it older than they are? -> words"""
    staged, words = os.path.join(folder, "s"), []
    mine = prints(staged)
    if not mine: words = ["no sources kept beside it: what it was built from is not known"]
    else:
        tree = differ(mine, prints(ROOT), ignore)
        good = differ(mine, prints(os.path.join(ROOT, published)), ignore) if published and os.path.isdir(os.path.join(ROOT, published)) else None
        show = lambda f: "%d files differ: %s%s" % (len(f), " ".join(f[:5]), " .." if len(f) > 5 else "")
        words.append("built from the tree as it is" if not tree else "built from the published files as they are" if good == [] else "WARNING built from neither the tree (%s) nor the published files%s" % (show(tree), " (%s)" % show(good) if good else ""))
        for n in names:
            p = os.path.join(folder, n)
            newer = [f for f in mine if os.path.exists(p) and os.path.getmtime(os.path.join(staged, f)) > os.path.getmtime(p)]
            if newer: words.append("WARNING %s is older than %d of its sources (%s ..)" % (n, len(newer), newer[0]))
    return "; ".join(words)


# ---- all of it
def patient(m, n, script, argv):
    """a tool as if started by itself, but the clocks it gives to what it starts run n times as long: on a busy computer a limit that ran out says nothing about the game"""
    real = subprocess.run
    def longer(*a, **k):
        if k.get("timeout"): k["timeout"] *= n
        return real(*a, **k)
    subprocess.run = longer
    sys.path[0] = os.path.dirname(os.path.abspath(script))
    if of(m, "patient"): m.patient(n)
    sys.argv = [script] + argv
    runpy.run_path(script, run_name="__main__")


def main(argv):
    pre = argparse.ArgumentParser(add_help=False); pre.add_argument("--tests")
    known, rest = pre.parse_known_args(argv[:3] if "--patient" in argv or "--do" in argv else argv)
    m = load_list(known.tests)
    QUIET[:] = of(m, "QUIET", QUIET)
    if "--patient" in argv[:3]: i = argv.index("--patient"); return patient(m, int(argv[i + 1]), argv[i + 2], argv[i + 3:])
    if "--do" in argv[:3]: i = argv.index("--do"); os.chdir(ROOT); return m.DO[argv[i + 1]](*argv[i + 2:])

    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--tests", metavar="FILE", help="the list (normally tests_<name of the project's folder>.py, or the only one, beside this file)")
    ap.add_argument("--form", default="short", choices=of(m, "FORMS", ("short", "long"))); ap.add_argument("--long", dest="form", action="store_const", const="long")
    ap.add_argument("--only", default="", help="names; c = c and all c-..., x = x1, x2, ..., too"); ap.add_argument("--list", action="store_true"); ap.add_argument("--jobs", type=int)
    ap.add_argument("--program", metavar="FOLDER", help="the programs of this folder are used as they are, not built"); ap.add_argument("--out", metavar="FOLDER", default=m.OUT)
    ap.add_argument("--patience", type=int); ap.add_argument("--limit", type=int); ap.add_argument("--quiet-wait", type=int, default=120)
    ap.add_argument("--minutes", type=float, help="after so many minutes nothing new starts; what was not reached is told by name (NOT REACHED)")
    if of(m, "options"): m.options(ap)
    o = ap.parse_args(argv)
    os.chdir(ROOT)
    o.out, o.built = os.path.relpath(o.out, ROOT), not o.program
    only = [n.rstrip("-") for n in o.only.split(",") if n]
    o.program, o.kept = os.path.relpath(o.program, ROOT) if o.program else o.out, os.path.join(o.out, "only" if only else o.form)
    o.log = os.path.join(o.kept, "log")
    # what may be left of somebody's work in the environment must not change a check; no window and no sound, whatever a tool forgets
    drop = {"MAKEFLAGS", "MFLAGS", "MAKELEVEL", "DISPLAY", "WAYLAND_DISPLAY"} | set(of(m, "ENV_DROP", ()))
    env = {k: v for k, v in os.environ.items() if k not in drop and not any(d.endswith("*") and k.startswith(d[:-1]) for d in drop)}
    env.update(SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")

    todo = m.checks(o)
    double = {c.name for c in todo if sum(d.name == c.name for d in todo) > 1}
    if double: sys.exit("test: two checks have one name: " + " ".join(sorted(double)))
    fits = lambda c, n: c.name == n or c.name.startswith(n + "-") or bool(re.fullmatch(re.escape(n) + r"\d+", c.name))
    unknown = [n for n in only if not any(fits(c, n) for c in todo)]
    if unknown: print("test: no such check: %s (--list)" % " ".join(unknown)); return 2
    if only: todo = [c for c in todo if any(fits(c, n) for n in only)]
    if not todo: print("test: the list is empty"); return 2
    if o.limit:
        for c in todo: c.limit = o.limit
    if o.list:
        short = lambda x: x if not os.path.isabs(x) else os.path.relpath(x, ROOT) if x.startswith(ROOT + os.sep) else os.path.basename(x)
        for c in todo:
            print("%-22s %6d s  %s%s" % (c.name, c.limit, "real time  " if c.real else "", " ".join(short(x) for x in c.cmd) or "no command, only told: " + c.known))
            if c.uncounted: print("%34s no count of things compared: %s" % ("", c.uncounted))
        return 0

    os.makedirs(o.log, exist_ok=True)
    own = open(os.path.join(o.out, ".run"), "w")
    try: fcntl.flock(own, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError: print("test: another run is using %s (--out FOLDER for one of its own)" % o.out); return 2
    try: times = json.load(open(os.path.join(o.out, "times.json")))
    except (OSError, ValueError): times = {}
    o.jobs = max(1, o.jobs or of(m, "JOBS", 0) or places())               # JOBS in a list: how many at a time if nobody says
    begun, load0, results, notes, printing, stopped, checked, going = time.time(), busy_now()[0], [], [], threading.Lock(), [False], [time.time()], []
    print("test: %s form, %d checks, %d at a time; load %.1f on %d processors, patience %s" % (o.form, len(todo), o.jobs, load0, CPUS, "1 (--limit)" if o.limit else o.patience or "%d now" % patience_now()), flush=True)

    def format_line(name, r): return "%-18s %-4s  %s  [%.0f s, computing %.0f%s]" % (name, r.word, r.line, r.secs, r.cpu, "; %d %s" % (r.things, r.unit) if r.things else "")

    def say(c, r):
        r.unit = c.count[1] if c.count else ""
        with printing:
            if stopped[0]: return
            results.append((c, r))
            print(format_line(c.name, r), flush=True)
            for l in r.why: print("       | " + l.strip()[:220])
            if r.word in ("FAIL", "NOT JUDGED") and r.log: print("       (all of it: %s)" % r.log, flush=True)

    def write(results, before=""):
        """the last line, last.txt and results.json: also after a stop, with what was not reached by name"""
        n = {w: sum(r.word == w for _, r in results) for w in ("PASS", "FAIL", "SKIP", "NOT JUDGED", "KNOWN", "NOT REACHED")}
        for c, r in results: r.unit = c.count[1] if c.count else ""
        final = "test%s: %s%d checks: %d PASS, %d FAIL, %d SKIP, %d NOT JUDGED%s; not passed: %d; %d s (computing %d, the longest check %d); load %.2f before, %.2f after" % (
            "" if o.form == "short" else "-" + o.form, before, len(results), n["PASS"], n["FAIL"], n["SKIP"], n["NOT JUDGED"], "".join(", %d %s" % (n[w], w) for w in ("KNOWN", "NOT REACHED") if n[w]),
            len(results) - n["PASS"], time.time() - begun, sum(r.cpu for _, r in results), max([r.secs for _, r in results] or [0]), load0, busy_now()[0])
        missed = [c.name for c, r in results if r.word == "NOT REACHED"]
        if missed: print("not reached: " + " ".join(missed), flush=True)
        print(final, flush=True)
        order = {c.name: i for i, c in enumerate(todo)}
        results.sort(key=lambda x: order.get(x[0].name, -1))
        with open(os.path.join(o.kept, "last.txt"), "w") as f:
            f.write("%s\n" % time.strftime("%Y-%m-%d %H:%M:%S") + "".join("note: %s\n" % t for t in notes) + "".join(format_line(c.name, r) + "\n" for c, r in results) + final + "\n")
        times.update({c.name: round(r.secs, 1) for c, r in results if r.secs and not r.hung})
        with open(os.path.join(o.out, "times.json"), "w") as f: json.dump(times, f, indent=0)
        ended = lambda t: time.strftime("%Y-%m-%d %H:%M", time.localtime(t))
        with open(os.path.join(o.kept, "results.json"), "w") as f:
            json.dump({"list": o.form, "pcb": o.program, "began": ended(checked[0]), "ended": ended(time.time()), "words": only, "jobs": o.jobs, "patience": max([r.patience for _, r in results] or [0]), "notes": notes, "last": final,
                       "checks": [dict(dict(name=c.name, kind=r.kind, word=r.word, passed=r.word == "PASS", judged=r.word in ("PASS", "FAIL", "KNOWN"), things=r.things, unit=r.unit, said=r.line, seconds=round(r.secs, 1), cpu=round(r.cpu, 1),
                                            patience=r.patience, ended=ended(time.time()), output=r.log, command=[os.path.relpath(x, ROOT) if os.path.isabs(x) else x for x in c.cmd]), **c.data) for c, r in results]}, f, indent=1)
        return n

    def note(text): notes.append(text); print("note: " + text, flush=True)

    def stop(*_):
        ps = list(running.values())
        for p in ps:
            try: os.killpg(p.pid, signal.SIGKILL)
            except (ProcessLookupError, PermissionError): pass
        stopped[0] = True                                                       # what the ended checks say now is not a result: say() drops it
        done = {c.name for c, _ in list(results)}
        rest = [(c, Result("NOT REACHED", "stopped while it ran" if c in going else "stopped before it began")) for c in todo if c.name not in done]
        print("test: interrupted, %d checks ended" % len(ps), flush=True); write(list(results) + rest, "INTERRUPTED, "); os._exit(130)

    signal.signal(signal.SIGINT, stop); signal.signal(signal.SIGTERM, stop)

    # the program
    was, no_program, no_rom = {}, None, skip_reason(m, Check("", "", 0, uncounted="-"), 0)
    b = m.build(o) if of(m, "build") and any(c.program for c in todo) else None      # dict(cmd, limit, makes: names in the folder, published: folder or "", ignore: patterns)
    if b:
        exes, missing = [os.path.join(o.program, n) for n in b["makes"]], lambda: [e for e in exes if not os.path.exists(e)]
        published, ignore = b.get("published", ""), b.get("ignore", ())
        if no_rom: no_program = Result("SKIP", no_rom)
        elif o.built:
            c = Check("build", b["cmd"], b["limit"], uncounted="it builds")
            r = run(m, c, o, env)
            if r.word == "PASS" and missing(): r.word, r.line = "FAIL", "no " + " ".join(missing())
            if r.word == "PASS":
                was = prints(os.path.join(o.out, "s"))
                newest = max([os.path.getmtime(p) for s in SOURCES for p in glob.glob(os.path.join(published, s))] or [0])
                r.line = "%s: %d %s files, the newest of %s" % (", ".join(exes), len(was), "published" if published else "of the tree's", time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(newest)))
            else: no_program = Result("FAIL", "no program: the build failed")
            r.kind = "build"; say(c, r)
        else:
            note("%s used as it is: %s" % (o.program, origin(o.program, b["makes"], published, ignore)))
            if missing(): note("NOT THERE: %s" % " ".join(missing()))           # the checks that use it fail by themselves
            if len(missing()) == len(exes): no_program = Result("FAIL", "no program in %s" % o.program)

    checked[0] = time.time()                                                   # tools/coverage.py: a program that is newer than the beginning of the checks is not the one they ran
    waiting = sorted(todo, key=lambda c: (c.real, -times.get(c.name, 0)))       # the longest first, as measured last time; without times: the order of the list
    used, held, quiet, change = [0], set(), {}, threading.Condition()

    def meet(a, b): return bool(a and b and ("*" in a or "*" in b or a & b))

    def may(c):
        if c.real: return not going and all(w.real for w in waiting)
        return used[0] + min(c.width, o.jobs) <= o.jobs and c.lock not in held and not any(meet(c.writes, g.reads | g.writes) or meet(c.reads, g.writes) for g in going)

    def work(c):
        try:
            if not c.cmd: r = Result("KNOWN", "not run: " + c.known)
            elif c.program and no_program: r = Result(no_program.word, no_program.line)
            else:
                why = skip_reason(m, c, 30 if o.form == "short" else 600)
                r = Result("SKIP", why) if why else run_real(m, c, o, env, quiet) if c.real else run(m, c, o, env)
        except Exception as e: r = Result("FAIL", "test.py itself: %s: %s" % (type(e).__name__, e))
        say(c, r)
        with change: used[0] -= min(c.width, o.jobs); held.discard(c.lock); going.remove(c); change.notify_all()

    threads = []
    with change:
        while waiting:
            if o.minutes and time.time() - begun > 60 * o.minutes: break
            c = next((c for c in waiting if may(c)), None)
            if not c: change.wait(timeout=5 if o.minutes else None); continue
            waiting.remove(c); used[0] += min(c.width, o.jobs); going.append(c)
            if c.lock: held.add(c.lock)
            threads.append(threading.Thread(target=work, args=(c,))); threads[-1].start()
    for t in threads: t.join()
    results += [(c, Result("NOT REACHED", "%g minutes were over" % o.minutes)) for c in waiting]

    if was and published:
        newer = differ(was, prints(published), ignore)
        if newer: note("published while the checks ran, not in this program: " + " ".join(newer))
    n = write(results)
    return 1 if n["FAIL"] else 3 if n["SKIP"] or n["NOT JUDGED"] or n["NOT REACHED"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
