"""The checks of this project for tools/test.py: docs/testing.md says what each one proves and what none of them does. T is the runner; T.Check explains the arguments.

The short form runs fewer rooms, seeds, recordings and invented calls than the long one; what is compared in a run is the same in both."""
import glob, os, re, subprocess

ROM, SHA1 = "baserom/game.sfc", "baserom/game.sha1"
OUT = "build/tests"
EMULATOR, SLOTS = "tools/mesen/Mesen", ("MESEN_SLOTS", 6, "/tmp/mesen-slot-%d-%d")                # as tools/mesen.py counts them
# the program's switches (pc/src): one that is left over in somebody's shell would change what the checks run
ENV_DROP = ["DKC1_*", "NATIVE", "NATIVE_*", "FRAMES", "LEVEL", "SEED", "RIGHT", "STILL", "HASH_EVERY", "PADS", "PEEK", "PLAY", "REC", "DUMP_AT", "FULL_DUMP", "APU_DUMP", "APU_LOG", "COVER", "INTERPRET",
            "MISSED", "SHOT_*", "STATE_TEST", "TRACE", "VIDEO_STATS"]
HINTS = [("build/lockstep/", "tools/pclockstep.py makes the recordings, docs/testing.md"), ("build/play/", "tools/play.py, docs/play.md"), ("src/", "make disasm")]
AREAS = ["kernel", "screens", "loader", "levelrun", "player", "ground", "objects", "things", "enemies1", "enemies2", "frames"]

# tools/ccheck.py, short form: one run for each area, a level or a recording in which the area's code runs (the areas' documents and handoffs name them).
# play<name>: a level played from its start to its goal by buttons (tools/play.py), as tools/pclockstep.py recorded it.
C_SHORT = {"kernel": "--levels 22", "screens": "--replays world", "loader": "--levels 8", "levelrun": "--levels 57", "player": "--levels 12", "ground": "--levels 7",
           "objects": "--levels 46", "things": "--levels 7", "enemies1": "--levels 22", "enemies2": "--levels 104", "frames": "--replays start"}
C_LONG_REPLAYS = "start,world,cranky,candy,funky,gameover,bonus,pause,ending,contest,team,water,playlevel1,playlevel22,playlevel10,playlevel224,playlevel227"
REPLAY_SHORT = ["world_1", "cranky_1", "gameover_1", "playlevel22_1"]
LOCK_SHORT = "candy,bonus,room:1,room:104,play:level1"              # Mesen2's logs of these are kept in build/lockstep; without them Mesen runs
ROOM_PIECES = [(1, 40), (41, 80), (81, 120), (121, 160), (161, 200), (201, 229)]
# the sound (tools/pclockstep.py --apu 1: the sound CPU's memory, the chip's registers and the echo buffer in every video frame, a difference is a FAIL)
SOUND_SHORT = "room:22,room:1"                                                      # room 1 has noise, room 22 has none
SOUND_SCREENS = "attract,start,world,cranky,water,beat:224,beatlast,ending"      # logos and title, the map, a house, water, two bosses, the ending
SOUND_ROOMS = "8,1,10,34,39,36,53,64,43,98,101,94,2,84,33,92,104"               # one room for each of the 17 songs that a level's routine names
SONG_1A = r"^song \$1A in the sound memory \(.*\): [1-9]\d* bytes of the song, the effects and the samples compared, 0 differ$"
WINDOW_LONG = [n + "_1" for n in "cranky beat224 beat225 beat226 beatthrow229 beatlast playlevel18 playlevel206 playgameover playcontest contest playteam water".split()]   # the last twelve: `rumble`
TIMED = ["pace", "sound", "frame_time"]                                          # tests of tools/check_window.py that measure real time: lines of their own, run alone at the end
MIN_PADS = 12                                                                    # a random play presses at least so many different sets of buttons


def options(ap):
    ap.add_argument("--src", default="src", metavar="FOLDER", help="rom: the byte match with another listing")
    ap.add_argument("--readers", default="", metavar="FOLDER", help="assets-: other readers tools/data_*.py")


def build(o):
    """from what the areas have published (kernel's files are the lead's and are taken from the tree, as `make cover` does)"""
    return dict(cmd="make -s -j2 pc window PCB=%s AREA=kernel" % o.out, limit=1800, makes=["dkc1_headless", "dkc1"], published="build/good", ignore=[r"native_table\.c$", r"^c/kernel\."])


def patient(n):
    """the emulator ends itself after --timeout seconds: longer on a busy computer"""
    import mesen
    run = mesen.run
    mesen.run = lambda script, seed=1, frames=20000, extra=None, timeout=None, rom=None: run(script, seed, frames, extra, (timeout or max(60, frames // 300 + 60)) * n, rom)


# ---- checks of its own (test.py --do <name> ...)
def do_pads(exe, seed, levels):
    """the random plays that `play` and the c- lines rest on: do their buttons vary, does the level run? (Until 2026-12-24 they did not: docs/TRAPS.md.) $0500: the buttons held"""
    bad = frames = 0
    levels = levels.split(",")
    for level in levels:
        env = dict(os.environ, NATIVE="0", FRAMES="4000", LEVEL=level, SEED=seed, RIGHT="1", HASH_EVERY="10", PEEK="500:2")
        p = subprocess.run([exe, "--enhanced", ROM], env=env, capture_output=True, text=True, timeout=300)
        pads = re.findall(r"^F \d+ \d+ (\w+)", p.stdout, re.M)
        good = p.returncode == 0 and len(set(pads)) >= MIN_PADS and "LEVEL FRAMES" in p.stdout
        bad += not good; frames += len(pads)
        print("%-4s level %s seed %s: %d different sets of buttons in %d frames; the level %s%s" % ("ok" if good else "FAIL", level, seed, len(set(pads)), len(pads), "ran" if "LEVEL FRAMES" in p.stdout else "did NOT run",
              "" if not p.returncode else "; exit %d %s" % (p.returncode, p.stderr.strip()[-200:])))
    print("pads: %d of %d random plays press at least %d different sets of buttons in their level; %d frames looked at" % (len(levels) - bad, len(levels), MIN_PADS, frames))
    return bad > 0


DO = {"rom": lambda src, out: T.rom_from(src, out, ROM, SHA1, "cfg/snes.cfg"), "pads": do_pads}


# ---- the list
def ccheck_ok(rc, line):
    """tools/ccheck.py ends with 1 for a FAIL, a broken run and for NODATA (a routine that the chosen runs never called, or that cannot be compared
    because it waits or never returns). With one level NODATA cannot be 0, so here it does not decide: the line shows the number. Decided by:
    no FAIL, no broken run, at least one routine compared by real calls, comparisons made. A crash of the tool leaves no such line."""
    m = re.match(r"\S+: (\d+) PASS, (\d+) FORCED, (\d+) WEAK, (\d+) FAIL, (\d+) NODATA of (\d+) routines; (\d+) runs, (\d+) broken; (\d+) comparisons", line)
    return bool(m) and int(m[4]) == 0 and int(m[8]) == 0 and int(m[1]) > 0 and int(m[9]) > 0 and int(m[7]) > 0


def replays(names): return ["build/lockstep/%s.replay" % n for n in names]


def checks(o):
    P, long, same = T.PY + " ", o.form == "long", T.same
    exe, win, ME = o.program + "/dkc1_headless", o.program + "/dkc1", "%s %s --tests %s --do " % (T.PY, T.ME, os.path.abspath(__file__))
    readers = (" --tools " + o.readers) if o.readers else ""
    runs = " --exe " + exe               # the assets- lines that run the program: levels (for a dump that is not kept yet), sound, faults; the others read kept logs, or run Mesen2
    frames, compared = (r" OK +(\d+) logic frames identical", "logic frames"), (r"(\d+) compared, +\d+ differ", "values")
    listing = ["src/bank*.s"]

    def tool(name, what, limit, **k): return T.Check(name, P + "tools/" + what, limit, **k)

    def lockstep(name, what, n, limit, count=frames, **k):
        """tools/pclockstep.py writes build/lockstep/<name>_1.replay again in every run, in place: nobody may read recordings meanwhile (a fault of that tool; until it is mended, here)"""
        writes = ["*"] if "--rooms" in what else [s.replace(":", "") + "_1" for s in what.split()[0].split(",")]
        return tool(name, "pclockstep.py --scenario %s --jobs 1 --exe %s" % (what, exe), limit, want=same(n) + "runs identical$", count=count, emulator="maybe", writes=writes, **k)

    def sound(name, what, n, limit, **k): return lockstep(name, what + " --apu 1", n, limit, count=(r"sound CPU, (\d+) samples identical", "samples of the sound CPU"), **k)

    def ccheck(name, area, what, limit):
        names = what.split("--replays ")[1].split()[0].split(",") if "--replays" in what else []
        ran = os.path.join(o.kept, "cover_%s.bin" % name)               # what ran in comparisons that counted: tools/left.py --coverage --cover <these files>
        return tool(name, "ccheck.py %s %s --sweep --jobs 1 --exe %s --cover %s" % (area, what, exe, ran), limit, fresh=[ran], line=r"^\S+: \d+ PASS, ", ok=ccheck_ok, count=(r"^\S+: \d+ PASS, .*; (\d+) comparisons", "comparisons"),
                    needs=listing + replays(n + "_1" for n in names), reads=[n + "_1" for n in names])

    def video(name, what, limit): return tool(name, "check_video.py --scenes %s --jobs 1 --exe %s" % (what, exe), limit, want=r"^[1-9]\d* pictures equal, 0 different$", count=(r"^(\d+) pictures equal", "pictures"),
                                              emulator="maybe", lock="video")

    def window(name, what, limit, recordings=["cranky_1"], **k):
        k = dict(dict(line=r"^check_window: ", want=r"^check_window: all passed$"), **k)
        return tool(name, "check_window.py --jobs 1 --program %s --out %s %s" % (win, os.path.join(o.kept, name), what), limit, count=(r"^ok ", "tests"), lock="window", needs=replays(recordings), reads=recordings, **k)

    c = [
        T.Check("make", "make", 120, want=r"^OK: \S+ matches$", uncounted="a SHA-1 of the whole ROM; `rom` counts the bytes", needs=listing, program=False),
        T.Check("rom", ME + "rom %s %s/rom" % (o.src, o.out), 300, want=r"^rom: 4194304 of 4194304 bytes equal", count=(r"^rom: (\d+) of", "bytes"), needs=listing, program=False),
        tool("entries-check", "find_entries.py --check", 120, want=r"is what the ROM gives$", count=(r"^ *(\d+)  entries in all", "entries"), program=False),
        tool("entries-verify", "find_entries.py --verify", 120, count=(r"^(\d+) instructions decoded", "instructions"), program=False),
        tool("spcdis", "spcdis.py --check", 120, want=r"left over 0 of \d+; 0 findings$", count=(r"^(\d+) instructions", "instructions"), program=False),
        tool("results", "results.py", 120, line=r"^results: ", want=r"^results: 0 of [1-9]\d* routines", count=(r"^results: \d+ of (\d+) routines", "routines"), needs=listing, program=False),
        tool("assets-catalogue", "check_assets.py catalogue" + readers, 300, line=r"^account: ", want=r"every byte once: yes", count=(r"^account: (\d+) lines", "lines of the account"), lock="assets", program=False),
        tool("assets-transfers", "check_assets.py transfers" + readers, 300, want=r"^DMA from ROM in [1-9]\d* plays: [1-9]\d* different transfers, 0 that no reader names$",
             count=(r"^DMA from ROM in \d+ plays: (\d+) different", "transfers"), lock="assets", program=False),
        tool("assets-texts", "check_assets.py texts" + readers, 300, want=r"^texts in [1-9]\d* plays: [1-9]\d* read whole", count=(r"^texts in \d+ plays: (\d+) read whole", "texts"), lock="assets", program=False),
        tool("assets-levels", "check_assets.py levels --later 300" + readers + runs, 3600 if long else 600, want=r"^229 levels, 0 problems$", count=compared, lock="assets"),
        tool("start", "check_start.py --exe " + exe + ("" if long else " --short"), 900, line=r"^check_start: ", want=r"^check_start: PASS: (\d+) of \1 parts$", count=(r"^ok +image: (\d+) files", "asset files"),
             needs=replays(REPLAY_SHORT) + ["build/play/level1.rec"], reads=REPLAY_SHORT),
        tool("sound-song1a", "spcmem.py" + runs, 600, want=SONG_1A, count=(r": (\d+) bytes of the song", "bytes"), needs=["build/play/level1.rec"]),
    ]
    play = dict(count=(r" plays identical, (\d+) fingerprints", "fingerprints"))
    replay = dict(count=(r" recordings identical, (\d+) fingerprints", "fingerprints"))
    spc = dict(want=r"^all equal$", count=(r" (\d+) writes equal", "writes"), lock="spc", program=False)
    if not long:
        c += [
            window("window", "--short", 1500, line=[r"^check_window: ", r"pictures equal"], want=r"^check_window: all passed; [1-9]\d* pictures equal, 0 different$", emulator="maybe"),
            tool("spc", "spccheck.py --quick", 600, **spc),
            lockstep("lockstep", LOCK_SHORT, 5, 600), sound("sound", SOUND_SHORT, 2, 600), sound("sound-volumes", SOUND_SHORT + " --volumes 50,0", 2, 600),
            tool("bus", "check_bus.py --exe " + exe, 900, want=r"^check_bus: 4 of 4 parts pass$", count=(r"(\d+) (?:and \d+ )?logic frames", "logic frames"), emulator=True, needs=["build/lockstep/beatlast_1.replay"]),
            tool("play", "playcheck.py --levels 22 --jobs 1" + runs, 600, want=same(2) + r"plays identical, [1-9]\d* fingerprints, [1-9]\d* calls of C$", **play),
            tool("replay", "replaycheck.py --every 1 --jobs 1%s %s" % (runs, " ".join(REPLAY_SHORT)), 600, want=same(4) + r"recordings identical, [1-9]\d* fingerprints$", needs=replays(REPLAY_SHORT), reads=REPLAY_SHORT, **replay),
            T.Check("pads", ME + "pads %s 1 22,57" % exe, 600, want=same(2).replace("^", "^pads: "), count=(r"; (\d+) frames looked at$", "frames")),
        ]
        return c + [ccheck("c-" + a, a, C_SHORT[a] + " --seconds 0.3", 600) for a in AREAS]
    # ---- the long form
    faults = dict(want=r"^(\d+) of \1 planted faults found$", count=(r"^(\d+) of \d+ planted faults found$", "faults"))
    names = subprocess.run([T.PY, "tools/check_window.py", "--list"], capture_output=True, text=True).stdout.split()
    untimed = " ".join(n for n in names if n not in TIMED)
    if not untimed or not set(TIMED) <= set(names): raise SystemExit("test: tools/check_window.py --list does not name its tests, or not %s" % " ".join(TIMED))
    c += [
        tool("spc", "spccheck.py", 3600, **spc), tool("spc-faults", "spccheck.py --faults", 3600, lock="spc", program=False, **faults),
        tool("assets-packed", "check_assets.py packed --fresh" + readers, 3600, want=r"^(\d+) packed blocks in the ROM, \1 unpacked by the original in Mesen2, 0 differ", count=(r", (\d+) unpacked by the original", "blocks"),
             emulator=True, lock="assets", program=False),
        tool("assets-sound", "check_assets.py sound" + readers + runs, 5400, want=r"^sound memory: [1-9]\d* bytes .* compared in [1-9]\d* songs, 0 differ$", count=(r"^sound memory: (\d+) bytes", "bytes"), lock="assets"),
        tool("assets-faults", "check_assets.py faults" + runs, 3600, lock="assets", **faults),
        tool("leaks", "../packaging/leak_check.py --plant build/dist/dkc1-linux.tar.gz", 1800, line=r"^leak_check --plant: ", want=r"^leak_check --plant: PASS: (\d+) of \1 as they should be$", count=(r"PASS: (\d+) of", "planted cases"),
             needs=["build/dist/dkc1-linux.tar.gz"], program=False, stretch=False),     # not in tools/: the patient start of test.py does not find its modules; it starts nothing
        window("window", untimed, 7200, recordings=WINDOW_LONG), window("window-c", "--native states_title states_recordings rewind_recordings", 3600),
        video("video-screens", "title,intro,attract,random,start,world,cranky,candy,funky,pause,bonus,gameover,practice,water,codes,language,contest,team,ending --every 40", 7200), video("video-kinds", "kinds", 7200),
        tool("play", "playcheck.py --levels spread --seeds 1-2 --jobs 1" + runs, 7200, want=same(25) + r"plays identical, [1-9]\d* fingerprints, [1-9]\d* calls of C$", **play),
        tool("replay", "replaycheck.py --every 1 --jobs 1" + runs, 14400, want=r"^([1-9]\d+) of \1 recordings identical, [1-9]\d* fingerprints$", needs=replays(["world_1"]), reads=["*"], **replay),
        T.Check("pads", ME + "pads %s 1 22,57,8,12,7,46,104" % exe, 1200, want=same(7).replace("^", "^pads: "), count=(r"; (\d+) frames looked at$", "frames")),
        tool("bus", "check_bus.py --exe " + exe, 1800, want=r"^check_bus: 4 of 4 parts pass$", count=(r"(\d+) (?:and \d+ )?logic frames", "logic frames"), emulator=True, needs=["build/lockstep/beatlast_1.replay"]),
        lockstep("lockstep-screens", "random,attract,start,world,gameover,cranky,candy,load,funky,water,practice,codes,language,ending,erase,bonus,contest,team,pause,beatlast,contestsave,contestload", 22, 7200),
        sound("sound-screens", SOUND_SCREENS, len(SOUND_SCREENS.split(",")), 7200), sound("sound-rooms", "room:n --rooms " + SOUND_ROOMS, len(SOUND_ROOMS.split(",")), 7200),
        sound("sound-play", "play:level1", 1, 3600, needs=["build/play/level1.rec"]),
        sound("sound-volumes", "room:22,room:1,water,beat:224 --volumes 50,0", 4, 3600),
    ]
    # tries: tools/check_window.py itself measures the pace and the sound up to four times
    c += [window("window-" + t.replace("_", "-"), t, 1200, line=[r"^(ok|FAILED) ", r"^check_window: "], want=r"; check_window: all passed$", real=True, tries=3 if t == "frame_time" else 1, stands=T.timed_failure_stands) for t in TIMED]
    # every finished recording of tools/play.py: the levels, and game, team, contest, takeover, turn, funky, gameover, animal222 (docs/play.md)
    recs = sorted(os.path.basename(p)[:-4] for p in glob.glob("build/play/*.rec") if ".part." not in p and ".guide" not in p and not os.path.basename(p).startswith("hang"))
    if recs: c.append(lockstep("lockstep-plays", ",".join("play:" + r for r in recs), len(recs), 10800))
    for i, (lo, hi) in enumerate(ROOM_PIECES):
        c += [lockstep("lockstep-rooms%d" % (i + 1), "room:n --rooms %d-%d" % (lo, hi), hi - lo + 1, 7200), video("video-rooms%d" % (i + 1), "rooms:%d-%d" % (lo, hi), 10800)]
    # --timeout 900: a run of levelrun with the usual invented calls computes for more than the 100 s the tool once had
    for a in AREAS: c += [ccheck("c-" + a, a, "--levels spread --seeds 1-2 --timeout 900", 21600), ccheck("c-%s-rec" % a, a, "--replays %s --timeout 900" % C_LONG_REPLAYS, 21600)]
    return c
