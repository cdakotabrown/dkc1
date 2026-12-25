#!/usr/bin/env python3
"""Every check of the project, one line for each result. docs/testing.md says what each one proves and what none of them does.

  tools/test.py [--long] [--only name,...] [--jobs 2] [--list]         `make test`, `make test-long`
  tools/test.py --program FOLDER --only ...     the checks of the program with FOLDER/dkc1_headless (and FOLDER/dkc1): a copy with a planted fault
  tools/test.py --src FOLDER --only rom         the byte match with another listing; --readers FOLDER: the checks of the data with other readers

Each check is a command of its own, in a process group of its own, with a time limit that ends the whole group. The program is built first, in
build/tests, from what the areas have published (build/good); the checks themselves and what they read (tools/, cfg/, src/, c/ for results.py and
spccheck.py) are the tree's. At most --jobs checks at once, each told to run one process.

A line:  <name>  PASS|FAIL|SKIP  <the check's own last line, as printed>  [<seconds> s, computing <seconds of processor time of the check and all it started>]
  PASS  the command ended with 0 (tools/ccheck.py: see ccheck_ok) AND its last line has the form and the numbers that were asked for
  FAIL  anything else; "time" in front if the limit was hit: under load that says nothing about the game, and it is still not a pass
  SKIP  not run, with the reason: no ROM, no emulator, no emulator place free, a recording that is not there
The last line sums up. Exit code 1 unless every line is PASS: a SKIP is not a pass.
The short form runs fewer rooms, seeds, recordings and invented calls than the long one; what is compared in a run is the same in both.
Output of every check: build/tests/log/<name>.out and .err; the lines of the last run: build/tests/last.txt."""
import argparse, fcntl, glob, hashlib, os, re, shutil, signal, subprocess, sys, threading, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PY = os.path.join(ROOT, ".venv/bin/python") if os.path.exists(os.path.join(ROOT, ".venv/bin/python")) else sys.executable
ROM = "baserom/game.sfc"
PCB = "build/tests"
LOG = os.path.join(PCB, "log")
AREAS = ["kernel", "screens", "loader", "levelrun", "player", "ground", "objects", "things", "enemies1", "enemies2", "frames"]

# tools/ccheck.py, short form: one run for each area, a level or a recording in which the area's code runs (the areas' documents and handoffs name them).
# play<name>: a level played from its start to its goal by buttons (tools/play.py), as tools/pclockstep.py recorded it.
C_SHORT = {"kernel": "--levels 22", "screens": "--replays world", "loader": "--levels 8", "levelrun": "--levels 57", "player": "--levels 12", "ground": "--levels 7",
           "objects": "--levels 46", "things": "--levels 7", "enemies1": "--levels 22", "enemies2": "--levels 104", "frames": "--replays start"}
# long form (--timeout 900: a run of levelrun with the usual invented calls computes for more than the tool's 100 s): the 12 levels of "spread" and the attract mode with two seeds, then recordings of screens, bosses, the ending and whole levels
C_LONG_REPLAYS = "start,world,cranky,candy,funky,gameover,bonus,pause,ending,contest,team,water,playlevel1,playlevel22,playlevel10,playlevel224,playlevel227"
REPLAY_SHORT = ["world_1", "cranky_1", "gameover_1", "playlevel22_1"]
LOCK_SHORT = "candy,bonus,room:1,room:104,play:level1"              # Mesen2's logs of these are kept in build/lockstep; without them Mesen runs
ROOM_PIECES = [(1, 40), (41, 80), (81, 120), (121, 160), (161, 200), (201, 229)]
# the sound (tools/pclockstep.py --apu 1: the sound CPU's memory, the chip's registers and the echo buffer in every video frame, a difference is a FAIL)
SOUND_SHORT = "room:22"
SOUND_SCREENS = "attract,start,world,cranky,water,beat:224,beatlast,ending"      # logos and title, the map, a house, water, two bosses, the ending
SOUND_ROOMS = "8,1,10,34,39,36,53,64,43,98,101,94,2,84,33,92,104"               # one room for each of the 17 songs that a level's routine names
SONG_1A = r"^song \$1A in the sound memory \(.*\): [1-9]\d* bytes of the song, the effects and the samples compared, 0 differ$"


def last(text, pattern=None):
    lines = [l.rstrip() for l in text.splitlines() if l.strip()]
    if pattern: lines = [l for l in lines if re.search(pattern, l)]
    return lines[-1] if lines else ""


class Check:
    """cmd: the command; limit: seconds; line: which line of the output is the result (the last one that fits, default: the last); want: the form
    it must have, with numbers that must be there (a run that compared nothing has no differences either); ok: a function of (exit code, line)
    instead of "exit code 0"; needs: files without which it is skipped; emulator: runs Mesen2; lock: checks with the same word never run together
    (they write the same files); program: uses the built program; rec: the recordings in build/lockstep it reads, if not those of needs ("*": all)."""
    def __init__(self, name, cmd, limit, line=None, want=None, ok=None, needs=(), emulator=False, lock=None, program=True, procs=1, rec=None):
        self.name, self.cmd, self.limit, self.line, self.want, self.ok = name, cmd.split() if isinstance(cmd, str) else cmd, limit, line, want, ok
        self.needs, self.emulator, self.lock, self.program, self.procs = list(needs), emulator, lock, program, procs
        # tools/pclockstep.py writes build/lockstep/<name>_<seed>.replay again in every run, in place: nobody may read recordings meanwhile
        # (a fault of that tool; until it is mended, here: a recording that one running check writes is not read or written by another)
        self.reads = {os.path.basename(n)[:-7] for n in self.needs if n.startswith("build/lockstep/")} if rec is None else set(rec)
        self.writes = set()
        if "tools/pclockstep.py" in self.cmd:
            sc = self.cmd[self.cmd.index("--scenario") + 1]
            self.writes = {"*"} if "--rooms" in self.cmd else {n.replace(":", "") + "_1" for n in sc.split(",")}


def ccheck_ok(rc, line):
    """tools/ccheck.py ends with 1 for a FAIL, a broken run and for NODATA (a routine that the chosen runs never called, or that cannot be compared
    because it waits or never returns). With one level NODATA cannot be 0, so here it does not decide: the line shows the number. Decided by:
    no FAIL, no broken run, at least one routine compared by real calls, comparisons made. A crash of the tool leaves no such line."""
    m = re.match(r"\S+: (\d+) PASS, (\d+) FORCED, (\d+) WEAK, (\d+) FAIL, (\d+) NODATA of (\d+) routines; (\d+) runs, (\d+) broken; (\d+) comparisons", line)
    return bool(m) and int(m[4]) == 0 and int(m[8]) == 0 and int(m[1]) > 0 and int(m[9]) > 0 and int(m[7]) > 0


def same(n):                     # "<n> of <n> ..." with the number that was asked for
    return r"^%d of %d " % (n, n)


def replays(names):
    return ["build/lockstep/%s.replay" % n for n in names]


def checks(long, o):
    exe, win, t = o.program + "/dkc1_headless", o.program + "/dkc1", o.readers
    P = PY + " "
    readers = (" --tools " + t) if t else ""
    runs = " --exe " + exe               # the assets- lines that run the program: levels (for a dump that is not kept yet), sound, faults; the others read kept logs, or run Mesen2
    c = [
        Check("make", "make", 120, want=r"^OK: \S+ matches$", program=False),
        Check("rom", [PY, os.path.abspath(__file__), "--rom-from", o.src], 300, want=r"^rom: 4194304 of 4194304 bytes equal", program=False),
        Check("entries-check", P + "tools/find_entries.py --check", 120, want=r"is what the ROM gives$", program=False),
        Check("entries-verify", P + "tools/find_entries.py --verify", 120, program=False),
        Check("spcdis", P + "tools/spcdis.py --check", 120, want=r"left over 0 of \d+; 0 findings$", program=False),
        Check("results", P + "tools/results.py", 120, line=r"^results: ", want=r"^results: 0 of [1-9]\d* routines", program=False),
        Check("assets-catalogue", P + "tools/check_assets.py catalogue" + readers, 300, line=r"^account: ", want=r"every byte once: yes", lock="assets", program=False),
        Check("assets-transfers", P + "tools/check_assets.py transfers" + readers, 300, want=r"^DMA from ROM in [1-9]\d* plays: [1-9]\d* different transfers, 0 that no reader names$", lock="assets", program=False),
        Check("assets-texts", P + "tools/check_assets.py texts" + readers, 300, want=r"^texts in [1-9]\d* plays: [1-9]\d* read whole", lock="assets", program=False),
    ]
    if not long:
        c += [
            Check("window", P + "tools/check_window.py --short --jobs 1 --program %s" % win, 1500, line=[r"^check_window: ", r"pictures equal"],
                  want=r"^check_window: all passed; [1-9]\d* pictures equal, 0 different$", emulator="maybe", lock="window",
                  needs=["build/lockstep/cranky_1.replay"]),
            Check("spc", P + "tools/spccheck.py --quick", 600, want=r"^all equal$", lock="spc", program=False),
            Check("lockstep", P + "tools/pclockstep.py --scenario %s --jobs 1 --exe %s" % (LOCK_SHORT, exe), 600, want=same(5) + "runs identical$", emulator="maybe"),
            Check("sound", P + "tools/pclockstep.py --scenario %s --apu 1 --jobs 1 --exe %s" % (SOUND_SHORT, exe), 600, want=same(1) + "runs identical$", emulator="maybe"),
            Check("sound-song1a", P + "tools/spcmem.py --exe %s" % exe, 600, want=SONG_1A, needs=["build/play/level1.rec"]),
            Check("play", P + "tools/playcheck.py --levels 22 --jobs 1 --exe %s" % exe, 600, want=same(2) + r"plays identical, [1-9]\d* fingerprints, [1-9]\d* calls of C$"),
            Check("replay", [PY, "tools/replaycheck.py", "--every", "1", "--jobs", "1", "--exe", exe] + REPLAY_SHORT, 600, want=same(len(REPLAY_SHORT)) + r"recordings identical, [1-9]\d* fingerprints$",
                  needs=replays(REPLAY_SHORT)),
            Check("assets-levels", P + "tools/check_assets.py levels --later 300" + readers + runs, 600, want=r"^229 levels, 0 problems$", lock="assets"),
        ]
        for a in AREAS:
            need = replays(n + "_1" for n in C_SHORT[a].split()[1].split(",")) if "--replays" in C_SHORT[a] else []
            c.append(Check("c-" + a, P + "tools/ccheck.py %s %s --seconds 0.3 --sweep --jobs 1 --exe %s" % (a, C_SHORT[a], exe), 600, line=r"^\S+: \d+ PASS, ", ok=ccheck_ok, needs=need))
        return c
    # ---- the long form
    c += [
        Check("spc", P + "tools/spccheck.py", 3600, want=r"^all equal$", lock="spc", program=False),
        Check("spc-faults", P + "tools/spccheck.py --faults", 3600, want=r"^(\d+) of \1 planted faults found$", lock="spc", program=False),
        Check("assets-levels", P + "tools/check_assets.py levels --later 300" + readers + runs, 3600, want=r"^229 levels, 0 problems$", lock="assets"),
        Check("assets-packed", P + "tools/check_assets.py packed --fresh" + readers, 3600, want=r"^(\d+) packed blocks in the ROM, \1 unpacked by the original in Mesen2, 0 differ", emulator=True, lock="assets", program=False),
        Check("assets-sound", P + "tools/check_assets.py sound" + readers + runs, 5400, want=r"^sound memory: [1-9]\d* bytes .* compared in [1-9]\d* songs, 0 differ$", lock="assets"),
        Check("assets-faults", P + "tools/check_assets.py faults" + runs, 3600, want=r"^(\d+) of \1 planted faults found$", lock="assets"),
        Check("window", P + "tools/check_window.py --jobs 1 --program %s" % win, 7200, line=r"^check_window: ", want=r"^check_window: all passed$", lock="window",
              needs=["build/lockstep/cranky_1.replay"]),
        Check("window-c", P + "tools/check_window.py --native --jobs 1 --program %s --out %s/check_native states_title states_recordings rewind_recordings" % (win, o.program), 3600,
              line=r"^check_window: ", want=r"^check_window: all passed$", lock="window", needs=["build/lockstep/cranky_1.replay"]),
        Check("video-screens", P + "tools/check_video.py --scenes title,intro,attract,random,start,world,cranky,candy,funky,pause,bonus,gameover,practice,water,codes,language,contest,team,ending "
              "--every 40 --jobs 1 --exe %s" % exe, 7200, want=r"^[1-9]\d* pictures equal, 0 different$", emulator="maybe", lock="video"),
        Check("video-kinds", P + "tools/check_video.py --scenes kinds --jobs 1 --exe %s" % exe, 7200, want=r"^[1-9]\d* pictures equal, 0 different$", emulator="maybe", lock="video"),
        Check("play", P + "tools/playcheck.py --levels spread --seeds 1-2 --jobs 1 --exe %s" % exe, 7200, want=same(25) + r"plays identical, [1-9]\d* fingerprints, [1-9]\d* calls of C$"),
        Check("replay", P + "tools/replaycheck.py --every 1 --jobs 1 --exe %s" % exe, 14400, want=r"^([1-9]\d+) of \1 recordings identical, [1-9]\d* fingerprints$",
              needs=["build/lockstep/world_1.replay"], rec="*"),
        Check("lockstep-screens", P + "tools/pclockstep.py --scenario random,attract,start,world,gameover,cranky,candy,load,funky,water,practice,codes,language,ending,erase,bonus,contest,team,pause,"
              "beatlast,contestsave,contestload --jobs 1 --exe %s" % exe, 7200, want=same(22) + "runs identical$", emulator="maybe"),
    ]
    c += [
        Check("sound-screens", P + "tools/pclockstep.py --scenario %s --apu 1 --jobs 1 --exe %s" % (SOUND_SCREENS, exe), 7200, want=same(len(SOUND_SCREENS.split(","))) + "runs identical$", emulator="maybe"),
        Check("sound-rooms", P + "tools/pclockstep.py --scenario room:n --rooms %s --apu 1 --jobs 1 --exe %s" % (SOUND_ROOMS, exe), 7200, want=same(len(SOUND_ROOMS.split(","))) + "runs identical$", emulator="maybe"),
        Check("sound-play", P + "tools/pclockstep.py --scenario play:level1 --apu 1 --jobs 1 --exe %s" % exe, 3600, want=same(1) + "runs identical$", emulator="maybe", needs=["build/play/level1.rec"]),
        Check("sound-song1a", P + "tools/spcmem.py --exe %s" % exe, 600, want=SONG_1A, needs=["build/play/level1.rec"]),
    ]
    # every finished recording of tools/play.py: the levels, and game, team, contest, takeover, turn, funky, gameover, animal222 (docs/play.md)
    recs = sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(ROOT, "build/play/*.rec")) if ".part." not in p and ".guide" not in p and not os.path.basename(p).startswith("hang"))
    if recs:
        c.append(Check("lockstep-plays", P + "tools/pclockstep.py --scenario %s --jobs 1 --exe %s" % (",".join("play:" + r for r in recs), exe), 10800,
                       want=same(len(recs)) + "runs identical$", emulator="maybe"))
    for i, (lo, hi) in enumerate(ROOM_PIECES):
        c.append(Check("lockstep-rooms%d" % (i + 1), P + "tools/pclockstep.py --scenario room:n --rooms %d-%d --jobs 1 --exe %s" % (lo, hi, exe), 7200,
                       want=same(hi - lo + 1) + "runs identical$", emulator="maybe"))
    for i, (lo, hi) in enumerate(ROOM_PIECES):
        c.append(Check("video-rooms%d" % (i + 1), P + "tools/check_video.py --scenes rooms:%d-%d --jobs 1 --exe %s" % (lo, hi, exe), 10800,
                       want=r"^[1-9]\d* pictures equal, 0 different$", emulator="maybe", lock="video"))
    for a in AREAS:
        c.append(Check("c-" + a, P + "tools/ccheck.py %s --levels spread --seeds 1-2 --sweep --timeout 900 --jobs 1 --exe %s" % (a, exe), 21600, line=r"^\S+: \d+ PASS, ", ok=ccheck_ok))
        names = C_LONG_REPLAYS.split(",")
        c.append(Check("c-%s-rec" % a, P + "tools/ccheck.py %s --replays %s --sweep --timeout 900 --jobs 1 --exe %s" % (a, C_LONG_REPLAYS, exe), 21600, line=r"^\S+: \d+ PASS, ", ok=ccheck_ok,
                       needs=replays(n + "_1" for n in names)))
    return c


# ---- the byte match, without the Makefile's folders: every bank assembled anew
def rom_from(src):
    out = os.path.join(ROOT, PCB, "rom")
    shutil.rmtree(out, ignore_errors=True); os.makedirs(out)
    banks = sorted(glob.glob(os.path.join(src, "bank*.s")))
    if not banks: sys.exit("rom: no listing in %s: make disasm" % src)
    objs = []
    for b in banks:
        objs.append(os.path.join(out, os.path.basename(b)[:-2] + ".o"))
        p = subprocess.run([os.path.join(ROOT, "tools/bin/ca65"), "-I", src, "-g", "-o", objs[-1], b], capture_output=True, text=True)
        if p.returncode: sys.exit("rom: %s: %s" % (os.path.basename(b), p.stderr.strip()[-300:]))
    p = subprocess.run([os.path.join(ROOT, "tools/bin/ld65"), "-C", os.path.join(ROOT, "cfg/snes.cfg"), "-o", os.path.join(out, "game.sfc")] + objs, capture_output=True, text=True)
    if p.returncode: sys.exit("rom: ld65: " + p.stderr.strip()[-300:])
    mine, rom = open(os.path.join(out, "game.sfc"), "rb").read(), open(os.path.join(ROOT, ROM), "rb").read()
    equal = sum(x == y for x, y in zip(mine, rom)) if mine != rom else len(rom)
    want = open(os.path.join(ROOT, "baserom/game.sha1")).read().split()[0]
    sha = hashlib.sha1(mine).hexdigest() == want and hashlib.sha1(rom).hexdigest() == want
    first = next((i for i, (x, y) in enumerate(zip(mine, rom)) if x != y), min(len(mine), len(rom)))
    print("rom: %d of %d bytes equal, %d banks assembled anew; SHA-1 %s%s" % (equal, len(rom), len(banks), "as baserom/game.sha1" if sha else "NOT as baserom/game.sha1",
                                                                              "" if mine == rom else "; first difference at file offset $%06X; %d bytes built" % (first, len(mine))))
    return 0 if mine == rom and sha else 1


# ---- running
def places_free():
    n = 0
    for k in range(int(os.environ.get("MESEN_SLOTS", "6"))):         # as tools/mesen.py counts them
        try:
            with open(os.path.join("/tmp", "mesen-slot-%d-%d" % (os.getuid(), k)), "a") as f:
                fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB); n += 1
        except OSError: pass
    return n


def skip_reason(c, wait):
    if not os.path.exists(os.path.join(ROOT, ROM)): return "no ROM (%s)" % ROM
    if c.name in ("make", "rom", "results") or c.cmd[1:2] == ["tools/ccheck.py"]:
        if not glob.glob(os.path.join(ROOT, "src/bank*.s")): return "no listing in src/ (make disasm)"
    for n in c.needs:
        if not os.path.exists(os.path.join(ROOT, n)): return "no %s (tools/pclockstep.py makes the recordings, docs/testing.md)" % n
    if c.emulator:
        if not os.path.exists(os.path.join(ROOT, "tools/mesen/Mesen")): return "no emulator (tools/setup.sh)"
        end = time.time() + wait
        while not places_free():
            if time.time() > end: return "no emulator place free (waited %d s)" % wait
            time.sleep(2)
    return ""


running, lock = {}, threading.Lock()


def end_group(p):
    for sig in (signal.SIGTERM, signal.SIGKILL):
        try: os.killpg(p.pid, sig)
        except (ProcessLookupError, PermissionError): return
        try: p.wait(5)
        except subprocess.TimeoutExpired: pass
        time.sleep(0.2)


def run(c, env):
    """-> (word, line, seconds, seconds of computing)"""
    start = time.time()
    out, err = os.path.join(ROOT, LOG, c.name + ".out"), os.path.join(ROOT, LOG, c.name + ".err")
    with open(out, "w") as fo, open(err, "w") as fe:
        p = subprocess.Popen(["nice"] + c.cmd, cwd=ROOT, stdout=fo, stderr=fe, stdin=subprocess.DEVNULL, env=env, start_new_session=True)
        with lock: running[c.name] = p
        rc, late, cpu = None, False, 0.0
        while True:                                              # wait4: the computing time of the check with all it started and waited for
            pid, status, ru = os.wait4(p.pid, os.WNOHANG)
            if pid:
                rc = p.returncode = os.waitstatus_to_exitcode(status); cpu = ru.ru_utime + ru.ru_stime; break
            if time.time() - start > c.limit: late = True; break
            time.sleep(0.05)
        end_group(p)                                             # also what a finished check left behind
        with lock: del running[c.name]
    text = open(out, errors="replace").read()
    if isinstance(c.line, list): line = "; ".join(last(text, l) for l in c.line if last(text, l))      # a check that ends with a second tool: both results
    else: line = last(text, c.line)
    said = line or last(open(err, errors="replace").read()) or "(no output)"
    secs = time.time() - start
    if late: return "FAIL", "time (limit %d s): %s" % (c.limit, said), secs, cpu
    good = c.ok(rc, line) if c.ok else rc == 0
    if good and c.want and not re.search(c.want, line): return "FAIL", "the last line is not what was asked for (%s): %s" % (c.want, said), secs, cpu
    if not good: return "FAIL", ("exit %d: " % rc if rc and not c.ok else "") + said, secs, cpu
    return "PASS", line, secs, cpu


def staged():
    """the files the program is built from, with their fingerprints"""
    d = {}
    for p in glob.glob(os.path.join(ROOT, PCB, "s/c/*.[ch]")) + glob.glob(os.path.join(ROOT, PCB, "s/pc/src/*.[ch]")):
        d[os.path.relpath(p, os.path.join(ROOT, PCB, "s"))] = hashlib.sha1(open(p, "rb").read()).hexdigest()
    return d


def published_since(was):
    now = []
    for f, h in sorted(was.items()):
        p = os.path.join(ROOT, "build/good", f)
        if os.path.exists(p) and hashlib.sha1(open(p, "rb").read()).hexdigest() != h and not f.endswith("native_table.c") and not f.startswith("c/kernel."): now.append(f)
    return now


def load():
    return open("/proc/loadavg").read().split()[0] if os.path.exists("/proc/loadavg") else "?"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--long", action="store_true"); ap.add_argument("--only", default=""); ap.add_argument("--jobs", type=int, default=2); ap.add_argument("--list", action="store_true")
    ap.add_argument("--program", help="a build folder with dkc1_headless (and dkc1) that is used as it is, not built"); ap.add_argument("--src", default="src")
    ap.add_argument("--readers", default="", help="the folder of the readers tools/data_*.py for tools/check_assets.py --tools")
    ap.add_argument("--limit", type=int, help="this time limit in seconds for every check, to try the runner itself")
    ap.add_argument("--rom-from", help=argparse.SUPPRESS)
    o = ap.parse_args()
    if o.rom_from: return rom_from(os.path.abspath(o.rom_from))
    os.chdir(ROOT)
    build = not o.program
    o.program = o.program or PCB
    todo = checks(o.long, o)
    only = [n for n in o.only.split(",") if n]
    unknown = [n for n in only if not any(c.name == n or c.name.startswith(n + "-") or re.fullmatch(re.escape(n) + r"\d+", c.name) for c in todo)]
    if unknown: sys.exit("test: no such check: %s (--list)" % " ".join(unknown))
    if only: todo = [c for c in todo if any(c.name == n or c.name.startswith(n + "-") or re.fullmatch(re.escape(n) + r"\d+", c.name) for n in only)]   # c = all of ccheck, lockstep-rooms = its pieces
    if o.limit:
        for c in todo: c.limit = o.limit
    if o.list:
        for c in todo: print("%-18s %5d s  %s" % (c.name, c.limit, " ".join(os.path.relpath(x, ROOT) if os.path.isabs(x) else x for x in c.cmd)))
        return 0
    os.makedirs(LOG, exist_ok=True)
    env = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
    for k in ("MAKEFLAGS", "MFLAGS", "MAKELEVEL"): env.pop(k, None)          # called by `make test`: the checks' own make is not a part of that one
    begun, load0, results, out = time.time(), load(), [], threading.Lock()

    def say(name, word, line, secs, cpu=0):
        with out:
            results.append((name, word, line, secs, cpu))
            print("%-18s %-4s  %s  [%.0f s, computing %.0f]" % (name, word, line, secs, cpu), flush=True)

    def stop(*_):
        with lock: ps = list(running.values())
        for p in ps: end_group(p)
        print("test: interrupted, %d checks ended" % len(ps), flush=True); os._exit(130)
    signal.signal(signal.SIGINT, stop); signal.signal(signal.SIGTERM, stop)

    # the program, from published files (kernel's are the lead's and are taken from the tree, as `make cover` does)
    was, program_ok = {}, True
    if any(c.program for c in todo):
        if not os.path.exists(ROM): program_ok = False; say("build", "SKIP", "no ROM (%s)" % ROM, 0)
        elif build:
            b = Check("build", "make -s -j2 pc window PCB=%s AREA=kernel" % PCB, 1800)
            word, line, secs, cpu = run(b, env)
            exes = [os.path.join(PCB, n) for n in ("dkc1_headless", "dkc1")]
            if word == "PASS" and not all(os.path.exists(e) for e in exes): word, line = "FAIL", "no program"
            was = staged()
            if word == "PASS":
                newest = max(os.path.getmtime(p) for p in glob.glob("build/good/c/*.[ch]") + glob.glob("build/good/pc/src/*.[ch]"))
                line = "%s, %s: %d published files, the newest of %s" % (exes[0], exes[1], len(was), time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(newest)))
            say("build", word, line, secs, cpu); program_ok = word == "PASS"
        else:
            program_ok = os.path.exists(os.path.join(o.program, "dkc1_headless"))
            print("program: %s, used as it is%s" % (o.program, "" if program_ok else ": NOT THERE"), flush=True)

    waiting, used, held, going = list(todo), [0], set(), []

    def meet(a, b): return bool(a and b and ("*" in a or "*" in b or a & b))
    def free(c): return not any(meet(c.writes, g.reads | g.writes) or meet(c.reads, g.writes) for g in going)
    cond = threading.Condition()

    def work(c):
        try:
            if c.program and not program_ok: word, line, secs, cpu = ("SKIP", "no ROM (%s)" % ROM, 0, 0) if not os.path.exists(ROM) else ("FAIL", "no program: the build failed", 0, 0)
            else:
                why = skip_reason(c, 600 if o.long else 30)
                word, line, secs, cpu = ("SKIP", why, 0, 0) if why else run(c, env)
        except Exception as e: word, line, secs, cpu = "FAIL", "tools/test.py itself: %s: %s" % (type(e).__name__, e), 0, 0
        say(c.name, word, line, secs, cpu)
        with cond:
            used[0] -= c.procs; held.discard(c.lock); going.remove(c); cond.notify_all()

    threads = []
    with cond:
        while waiting:
            c = next((c for c in waiting if used[0] + min(c.procs, o.jobs) <= o.jobs and c.lock not in held and free(c)), None)
            if not c: cond.wait(); continue
            waiting.remove(c); used[0] += min(c.procs, o.jobs); c.procs = min(c.procs, o.jobs)
            if c.lock: held.add(c.lock)
            going.append(c)
            threads.append(threading.Thread(target=work, args=(c,))); threads[-1].start()
    for t in threads: t.join()

    n = {w: sum(1 for r in results if r[1] == w) for w in ("PASS", "FAIL", "SKIP")}
    newer = published_since(was) if was else []
    if newer: print("note: published while the checks ran, not in this program: %s" % " ".join(newer), flush=True)
    final = "test%s: %d checks: %d PASS, %d FAIL, %d SKIP; not passed: %d; %d s (computing %d, the longest check %d); load %s before, %s after" % (
        "-long" if o.long else "", len(results), n["PASS"], n["FAIL"], n["SKIP"], n["FAIL"] + n["SKIP"], time.time() - begun, sum(r[4] for r in results),
        max(r[3] for r in results) if results else 0, load0, load())
    print(final, flush=True)
    with open(os.path.join(PCB, "last.txt"), "w") as f:
        f.write("%s\n" % time.strftime("%Y-%m-%d %H:%M:%S"))
        order = {c.name: i for i, c in enumerate(todo)}
        for r in sorted(results, key=lambda r: order.get(r[0], -1)): f.write("%-18s %-4s  %s  [%.0f s, computing %.0f]\n" % r)
        f.write(final + "\n")
    return 0 if n["PASS"] == len(results) and results else 1


if __name__ == "__main__":
    sys.exit(main())
