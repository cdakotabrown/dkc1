#!/usr/bin/env python3
"""The first start and the starts after it (docs/assets.md, "The asset files"): the program writes its asset files out of the ROM once and then plays from them alone.

  tools/check_start.py [--exe build/pc/dkc1_headless] [--jobs 3] [--short] [part...]

parts, all without a name:
  table    pc/src/assets_table.h is what tools/asset_files.py makes of cfg/assets.txt, every byte of the ROM in exactly one file; it holds no contents
  image    --import writes the folder; the 4 MiB the program makes of it again are the ROM (SHA-1); a second import writes the same files
  play     with every file in baserom/ covered up (a mount of its own, unshare -rm): the recordings played from the folder print, line for line, what the same program prints
           with the ROM: all memory in every logic frame, once in parity mode and once with the readable C; tools/replaycheck.py and tools/play.py --check from the folder, too
  spoiled  each file with one byte changed, then each file missing: the program refuses to start and names the file (--short: every 10th)
  together a file and its line in contents.txt changed together, so that they agree with each other: refused all the same, by the sums in the program (all files; --short: every 10th)
  wrong    another edition, another game, a changed byte, a copier's header, a short file: refused with a sentence, nothing written

What a player sees of it (the window, the ROM dropped on it, kills at each step, a full disk) is tools/check_window.py first_start rom_beside_program killed disk_full files_*.
Last line: check_start: PASS or FAIL and the numbers."""
import argparse, hashlib, os, re, shutil, subprocess, sys, zlib
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game

ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
ap.add_argument("--exe", default=os.path.join(game.ROOT, "build/pc/dkc1_headless")); ap.add_argument("--rom", default=os.path.join(game.ROOT, "baserom/game.sfc"))
ap.add_argument("--out", help="work folder (default: check_start beside the program)"); ap.add_argument("--jobs", type=int, default=3); ap.add_argument("--short", action="store_true")
ap.add_argument("--recordings", default="cranky_1,gameover_1,world_1,playlevel22_1"); ap.add_argument("--play", default="level1")
ap.add_argument("parts", nargs="*")
args = ap.parse_args()
EXE, ROM = os.path.abspath(args.exe), os.path.abspath(args.rom)
OUT = os.path.abspath(args.out or os.path.join(os.path.dirname(EXE), "check_start"))
FOLDER = os.path.join(OUT, "assets")
SHA1 = re.search(r'GAME_ROM_SHA1 "(\w+)"', open(os.path.join(game.ROOT, "pc/src/game_port.h")).read())[1]
HIDE = 'for f in "$0"/*; do mount --bind /dev/null "$f" || exit 97; done; exec "$@"'


class Failed(Exception): pass
def need(ok, text):
    if not ok: raise Failed(text)
def run(*command, hide=False, env={}, timeout=600):
    if hide: command = ("unshare", "-rm", "sh", "-c", HIDE, os.path.realpath(os.path.dirname(ROM))) + command
    p = subprocess.run(("nice",) + command, capture_output=True, text=True, errors="replace", timeout=timeout, cwd=game.ROOT, env=dict(os.environ, **env))
    need(p.returncode != 97, "the ROM cannot be covered up here (unshare -rm, mount --bind): " + p.stderr[-300:])
    return p
def files(folder): return {os.path.relpath(os.path.join(d, f), folder): os.path.join(d, f) for d, _, fs in os.walk(folder) for f in fs}
def sums(folder): return {n: hashlib.sha1(open(p, "rb").read()).hexdigest() for n, p in files(folder).items()}
def install(folder, rom=ROM):
    shutil.rmtree(folder, ignore_errors=True)
    return run(EXE, "--import", rom, folder)
def ready():
    if not os.path.exists(FOLDER + "/contents.txt"):
        p = install(FOLDER); need(p.returncode == 0, "--import: " + p.stderr)


def table():
    p = run(sys.executable, os.path.join(game.ROOT, "tools/asset_files.py"), "--check")
    need(p.returncode == 0, (p.stdout + p.stderr).strip()[-300:])
    text = open(os.path.join(game.ROOT, "pc/src/assets_table.h")).read()
    pieces, names = text[text.index("asset_pieces[]"):].split("};")[:2]
    left = re.sub(r"static const AssetPiece|static const AssetFile|asset_\w+\[\] = \{|\{0x[0-9A-F]{1,6},\d{1,7}\},?|\{ \"[\w./-]+\", \d+, \d+, \d+, 0x[0-9a-f]{1,16}ull \},|\s", "", pieces + names)
    need(not left, "assets_table.h holds something else than places, sizes, names and sums: " + left[:100])
    short = [m[1] for m in re.finditer(r'\{ "([\w./-]+)", \d+, \d+, (\d+), 0x([0-9a-f]+)ull', text) if int(m[2]) < 32 and m[3] != "0"]
    need(not short, "a sum of a few bytes gives them away: %s" % short[:5])
    return p.stdout.strip().split(": ", 2)[-1]


def image():
    p = install(FOLDER)
    need(p.returncode == 0, "--import: " + p.stderr)
    first, back = sums(FOLDER), os.path.join(OUT, "image.bin")
    p = run(EXE, "--image", FOLDER, back, hide=True)
    need(p.returncode == 0 and hashlib.sha1(open(back, "rb").read()).hexdigest() == SHA1, "the folder does not give the ROM back: " + p.stderr)
    os.remove(back)
    need(run(EXE, "--import", ROM, FOLDER).returncode == 0 and sums(FOLDER) == first, "a second import wrote other files")
    need(sorted(os.listdir(OUT)) == sorted(set(os.listdir(OUT)) - {n for n in os.listdir(OUT) if n.startswith("assets.")}), "left beside the folder: %s" % os.listdir(OUT))
    return "%d files give the ROM back, SHA-1 %s" % (len(first), SHA1[:8])


def play():
    ready()
    wrapper = os.path.join(OUT, "from_folder.sh")
    open(wrapper, "w").write('#!/bin/bash\nA=(); for a in "$@"; do case "$a" in *game.sfc) A+=("%s") ;; *) A+=("$a") ;; esac; done\nexec unshare -rm sh -c \'%s\' "%s" "%s" "${A[@]}"\n'
                             % (FOLDER, HIDE, os.path.realpath(os.path.dirname(ROM)), EXE))         # the tools read the ROM themselves; the program they start does not get it
    os.chmod(wrapper, 0o755)
    need(run(EXE, ROM, hide=True).returncode != 0, "the ROM is not covered up: the program still reads it")
    todo = [(n, mode) for n in args.recordings.split(",") for mode in ("--parity", "--enhanced")] + [("play:" + args.play, "--parity")]
    def one(job):
        name, mode = job
        env, more = {"HASH_EVERY": "1", "NATIVE": "0" if mode == "--parity" else "1"}, ["build/lockstep/%s.replay" % name]
        if name.startswith("play:"): env["REC"], more = "build/play/%s.rec" % name[5:], []
        a, b = run(EXE, mode, ROM, *more, env=env), run(EXE, mode, FOLDER, *more, env=env, hide=True)
        lines = [l for l in a.stdout.splitlines() if l.startswith("LS ")]
        need(len(lines) > 100, "%s %s: only %d fingerprints: %s" % (name, mode, len(lines), a.stderr[-300:]))
        need((a.returncode, a.stdout) == (b.returncode, b.stdout), "%s %s: from the folder something else happens than with the ROM: %s" % (name, mode, b.stderr[-300:]))
        return len(lines)
    with ThreadPoolExecutor(args.jobs) as pool: total = sum(pool.map(one, todo))
    p = run(sys.executable, "tools/replaycheck.py", "--exe", wrapper, "--jobs", str(args.jobs), *args.recordings.split(","))
    need(p.returncode == 0, "replaycheck: " + (p.stdout + p.stderr)[-500:])
    q = run(sys.executable, "tools/play.py", "--check", args.play, "--exe", wrapper)
    need(q.returncode == 0 and "OK" in q.stdout, "play: " + (q.stdout + q.stderr)[-500:])
    return "%d runs without the ROM equal to those with it, %d fingerprints; replaycheck: %s; play: %s" % (len(todo), total, p.stdout.strip().splitlines()[-1], q.stdout.split(" | ")[0].strip())


def spoiled():
    ready()
    names = sorted(files(FOLDER))
    if args.short: names = names[::10] + ["contents.txt"]
    def one(job):
        n, worker = job[1], os.path.join(OUT, "spoil%d" % job[0])
        path = os.path.join(worker, "assets", n)
        whole = open(path, "rb").read()
        body = bytearray(whole); body[(job[2] * 7919) % len(body)] ^= 1 << job[2] % 8
        open(path, "wb").write(body)
        p = run(EXE, "--image", worker + "/assets", worker + "/image.bin")
        os.remove(path)
        q = run(EXE, "--image", worker + "/assets", worker + "/image.bin")
        open(path, "wb").write(whole)
        need(p.returncode == 1 and "assets/%s is damaged" % n in p.stderr, "%s with a changed byte: exit %d %s" % (n, p.returncode, p.stderr))
        need(q.returncode == 1 and "assets/%s is missing" % n in q.stderr, "%s missing: exit %d %s" % (n, q.returncode, q.stderr))
    def worker(k):
        folder = os.path.join(OUT, "spoil%d" % k)
        shutil.rmtree(folder, ignore_errors=True); shutil.copytree(FOLDER, folder + "/assets")
        for i, n in enumerate(names):
            if i % args.jobs == k: one((k, n, i))
        need(run(EXE, "--image", folder + "/assets", folder + "/image.bin").returncode == 0, "the files put right again are refused")
        shutil.rmtree(folder)
    with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(worker, range(args.jobs)))
    return "%d files: a changed byte and a missing file named each time" % len(names)


def together():
    ready()
    folder = os.path.join(OUT, "together")
    shutil.rmtree(folder, ignore_errors=True); shutil.copytree(FOLDER, folder + "/assets")
    names, listed = sorted(set(files(FOLDER)) - {"contents.txt"}), folder + "/assets/contents.txt"
    lines, by = open(listed, "rb").read(), {"file": 0, "whole": 0, "same": 0}
    for i, n in enumerate(names[::10] if args.short else names):
        path = os.path.join(folder, "assets", n)
        whole = open(path, "rb").read()
        body = bytearray(whole); body[(i * 7919) % len(body)] ^= 1 << i % 8
        open(path, "wb").write(body)
        text, found = re.subn(rb"(?m)^(%s \d+) \w{8} " % re.escape(n.encode()), lambda m: m[1] + b" %08x " % zlib.crc32(body), lines[:lines.index(b"\nend ") + 1])
        need(found == 1, "contents.txt does not name " + n)
        open(listed, "wb").write(text + b"end %08x\n" % zlib.crc32(text))
        p = run(EXE, "--image", folder + "/assets", folder + "/image.bin")
        open(path, "wb").write(whole)
        own, all_of_it = "assets/%s is damaged" % n in p.stderr, "together they are not the game" in p.stderr
        if p.returncode == 0 and n.endswith(".png"):  # a byte of the picture's packing that changes nothing in it: then the game has to be whole
            need(hashlib.sha1(open(folder + "/image.bin", "rb").read()).hexdigest() == SHA1, "%s and its line changed: accepted, and the game is another one" % n)
            by["same"] += 1
            continue
        need(p.returncode == 1 and (own or all_of_it and len(whole) < 32), "%s and its line changed: exit %d %s" % (n, p.returncode, p.stderr))
        by["file" if own else "whole"] += 1
    shutil.rmtree(folder)
    return "%d files with their lines: %d named by their own sum or form, %d under 32 bytes seen by the sum of the whole, %d pictures whose changed byte changes nothing (the game whole)" % (sum(by.values()), by["file"], by["whole"], by["same"])


def wrong():
    rom = open(ROM, "rb").read()
    def change(at, v): d = bytearray(rom); d[at] = v; return bytes(d)
    cases = {"revision 0": (change(0xFFDB, 0), "version 1.0"), "revision 1": (change(0xFFDB, 1), "version 1.1"), "another country": (change(0xFFD9, 2), "not American"),
             "another game": (bytes(0x400000), "another game"), "one changed byte": (change(0x123456, rom[0x123456] ^ 1), "some bytes of it were changed"),
             "a copier's header": (bytes(512) + rom, ""), "a short file": (rom[:-1], "4 MiB"), "an empty file": (b"", "4 MiB")}
    folder = os.path.join(OUT, "wrong")
    for what, (body, sentence) in cases.items():
        path = os.path.join(OUT, "wrong.sfc")
        open(path, "wb").write(body)
        p = install(folder, path)
        os.remove(path)
        if what == "a copier's header":               # taken off, as in the window program
            need(p.returncode == 0 and sums(folder) == sums(FOLDER), "a ROM with a copier's header: " + p.stderr); shutil.rmtree(folder); continue
        need(p.returncode == 1 and sentence in p.stderr, "%s: exit %d, %s" % (what, p.returncode, p.stderr))
        need(not os.path.exists(folder) and not os.path.exists(folder + ".new"), what + ": something was written")
    return "%d files refused with a sentence, 1 with a copier's header taken" % (len(cases) - 1)


def main():
    parts = [table, image, play, spoiled, together, wrong]
    unknown = set(args.parts) - {p.__name__ for p in parts}
    if unknown: sys.exit("no such part: %s" % " ".join(sorted(unknown)))
    os.makedirs(OUT, exist_ok=True)
    failed, said = [], []
    for p in parts:
        if args.parts and p.__name__ not in args.parts: continue
        try: said.append("%s: %s" % (p.__name__, p())); print("ok     " + said[-1], flush=True)
        except (Failed, subprocess.TimeoutExpired) as e: failed.append(p.__name__); print("FAILED %s: %s" % (p.__name__, e), flush=True)
    print("check_start: %s: %d of %d parts%s" % ("FAIL" if failed else "PASS", len(said), len(said) + len(failed), "; failed: " + ", ".join(failed) if failed else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
