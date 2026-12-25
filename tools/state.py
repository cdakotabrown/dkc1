#!/usr/bin/env python3
"""What was invented in a call that differs: one run as tools/ccheck.py starts it, with NATIVE_STATE=1; prints the NFAIL, STATE and NATIVE lines (address:invented(real)).

  tools/state.py EXE ROUTINE REPLAY [SEED]        EXE: a dkc1_headless; ROUTINE: as for ccheck.py (routine, file or area); REPLAY: build/lockstep/<REPLAY>_1.replay
                                                  SECS=n in the environment: seconds for invented calls (default 1, as in ccheck.py)

The differences of a run depend on seed, seconds and program: take the ones of the ccheck.py run that failed. Exit code 1 if a call differed."""
import glob, os, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from ccheck import only
if len(sys.argv) < 4 or sys.argv[1].startswith("-"): print(__doc__); sys.exit(2)
os.chdir(game.ROOT); os.makedirs("build/state", exist_ok=True)
exe, name, rep = sys.argv[1:4]; name = only(name); seed = sys.argv[4] if len(sys.argv) > 4 else "1"
code = bytearray(0x400000)
for f in glob.glob("src/bank*.s"):
    for m in re.finditer(r"^\s+(?!\.)\S.*; ([0-9A-F]{6})\b", open(f).read(), re.M): code[int(m.group(1), 16) & 0x3FFFFF] = 1
cf = tempfile.NamedTemporaryFile(dir="build/state", prefix="ccode"); cf.write(code); cf.flush()
env = dict(os.environ, NATIVE="check", NATIVE_ONLY=name, NATIVE_FUZZ="8", NATIVE_SAMPLES="400", NATIVE_FORCE="20", NATIVE_SECONDS=os.environ.get("SECS", "1"), NATIVE_SEED=seed, NATIVE_CODE=cf.name, NATIVE_STATE="1", NATIVE_COVER=cf.name + ".cov",
           SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
p = game.run_limited(["nice", exe, "--enhanced", os.path.join(game.DIR, game.ROM), "build/lockstep/%s_1.replay" % rep], 250, env=env, capture_output=True, text=True, errors="replace")
if os.path.exists(cf.name + ".cov"): os.unlink(cf.name + ".cov")
if p.returncode or not any(l.startswith("NATIVE ") for l in p.stdout.splitlines()): sys.exit("state: exit %d, no result: %s" % (p.returncode, p.stderr.strip()[-300:]))
for l in p.stdout.splitlines():
    if l.startswith(("STATE", "LSTATE", "  NFAIL", "NFAIL", "NATIVE ", "R4212")): print(l[:3000])
sys.exit(any(l.strip().startswith("NFAIL") for l in p.stdout.splitlines()))
