# taken over from https://github.com/cdakotabrown/umihara-kawase, commit b417c6f (MIT, licences/umihara-kawase.txt)
"""Where the tools find the game: the ROM and the map of its code and data (made from cfg/code_map.txt)."""
import os

ROOT = DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = "dkc1"
ROM = os.path.join("baserom", "game.sfc")                        # relative to DIR
CDL = os.path.join("build", "game.cdl")


def run_limited(command, seconds, **more):
    """subprocess.run with a limit in seconds of COMPUTING: a limit by the clock breaks good runs when others use the computer, too. By the clock it is 8 times as much, for a program that only waits.
    Raises subprocess.TimeoutExpired for both."""
    import shutil, signal, subprocess
    limit = shutil.which("prlimit")
    p = subprocess.run(([limit, "--cpu=%d" % seconds] if limit else []) + list(command), timeout=seconds * 8, **more)
    if p.returncode in (-signal.SIGXCPU, -signal.SIGKILL): raise subprocess.TimeoutExpired(command, seconds)
    return p
