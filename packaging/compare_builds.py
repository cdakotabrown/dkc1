#!/usr/bin/env python3
"""The same recordings played by two builds of the headless program: every fingerprint of every logic frame must be equal.

  packaging/compare_builds.py <program A> <program B> [--wine] [recording ...]     default: world_1 cranky_1 gameover_1 playlevel22_1

For a build by another compiler or for another system (build/win/dkc1_headless.exe) against the one the checks were run with.
Each recording (build/lockstep/<name>.replay, made by tools/pclockstep.py) is played by the translated code (NATIVE=0) and
with the readable C in its place (NATIVE=1); a fingerprint covers WRAM, VRAM, CGRAM, OAM and SRAM (pc/src/main.c).
A program whose name ends in .exe is started as it is (from WSL that is Windows itself) or, with --wine, under Wine:
a test under Wine is not a test on Windows. After the idea of packaging/compare_builds.py of the sister project
Donkey Kong Country 2 (same author, MIT); written anew for this program."""
import os, subprocess, sys

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT = "world_1 cranky_1 gameover_1 playlevel22_1".split()


def play(program, recording, native, wine):
    env = dict(os.environ, HASH_EVERY="1", NATIVE=native)
    command = [program, "--enhanced", os.path.join("baserom", "game.sfc"), recording]
    if program.lower().endswith(".exe"):
        if wine: command.insert(0, "wine"); env["WINEDEBUG"] = "-all"
        else: env["WSLENV"] = ":".join(filter(None, [env.get("WSLENV"), "HASH_EVERY", "NATIVE"]))     # WSL hands over only what is named here
    p = subprocess.run(command, cwd=TOP, env=env, capture_output=True, text=True, errors="replace", timeout=1800)
    if p.returncode: sys.exit("%s NATIVE=%s %s: exit %d %s" % (program, native, recording, p.returncode, p.stderr.strip()[-300:]))
    return [l for l in p.stdout.splitlines() if l.startswith("LS ")]


def main():
    args = [a for a in sys.argv[1:] if a != "--wine"]
    wine = "--wine" in sys.argv
    if len(args) < 2: sys.exit(__doc__)
    a, b, names = os.path.abspath(args[0]), os.path.abspath(args[1]), args[2:] or DEFAULT
    same = total = 0
    for name in names:
        recording = os.path.join("build", "lockstep", name + ".replay")
        if not os.path.exists(os.path.join(TOP, recording)): sys.exit("no such recording: " + recording)
        for native in "01":
            x, y = play(a, recording, native, False), play(b, recording, native, wine)
            total += 1
            first = next((i for i, (p, q) in enumerate(zip(x, y)) if p != q), None)
            if first is not None: print("%s NATIVE=%s: first difference: %s | %s" % (name, native, x[first], y[first]))
            elif len(x) != len(y) or len(x) < 100: print("%s NATIVE=%s: %d fingerprints against %d" % (name, native, len(x), len(y)))
            else: same += 1; print("%s NATIVE=%s: %d fingerprints equal" % (name, native, len(x)))
    print("%d of %d plays identical in both builds%s" % (same, total, " (the second under Wine)" if wine and b.lower().endswith(".exe") else ""))
    sys.exit(same != total)


if __name__ == "__main__":
    main()
