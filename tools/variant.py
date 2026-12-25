#!/usr/bin/env python3
"""A copy of the program with changed lines: for planted faults, and for a check with one of its parts taken out. Never touches c/ or pc/.

  tools/variant.py <name> [--base FOLDER] [--area kernel] [--out build/variant] <file> <from> <to> [<file> <from> <to> ...]      -> <out>/<name>/dkc1_headless

<file>: c/x.c or pc/src/x.c. <from> must be there exactly once, in the state that is staged in the base. Several changes of one file are made one after the other.
The base is a build folder; it is brought up to date first (`make pc PCB=<base> AREA=<area>`), so give one of your own, never one that others test with. The default is
build/variant/base, made on first use with the objects of build/tests where they are there (else some minutes); area kernel: everything as published (build/good); your
own area: your files from the tree. Compiled and linked with the commands that make itself would use. The last line is the program's path; then for example

  tools/ccheck.py kernel --levels 22 --exe build/variant/<name>/dkc1_headless
  tools/test.py --program build/variant/<name> --only c-,replay

A change in a header (.h), in pc/3rd/ or in the translated code cannot be made here."""
import argparse, os, shlex, shutil, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("name"); ap.add_argument("--base", default="build/variant/base"); ap.add_argument("--area", default=os.environ.get("VAREA", "kernel")); ap.add_argument("--out", default="build/variant")
    ap.add_argument("changes", nargs="*", metavar="file from to")
    a = ap.parse_intermixed_args()
    if not a.changes or len(a.changes) % 3: ap.error("changes are threes: <file> <from> <to>")
    here = lambda p: os.path.relpath(os.path.abspath(p), game.ROOT)         # make's targets are relative to the project
    base, out = here(a.base), os.path.join(here(a.out), a.name)
    os.chdir(game.ROOT)
    if out == base: sys.exit("variant: the name of the copy is the base's")
    if a.base == ap.get_default("base") and not os.path.exists(base):
        for d in ("obj", "s"):
            if os.path.exists("build/tests/" + d): shutil.copytree("build/tests/" + d, os.path.join(base, d))      # with their times: only what is older than its source is compiled
    make = ["make", "pc", "PCB=" + base, "AREA=" + a.area]
    p = subprocess.run(["nice"] + make + ["-s", "-j2"], capture_output=True, text=True)
    if p.returncode: sys.exit("variant: the base does not build: " + p.stderr.strip()[-600:])

    by = {}
    for f, old, new in zip(a.changes[0::3], a.changes[1::3], a.changes[2::3]):
        staged = os.path.join(base, "s", f)
        if not f.endswith(".c") or not os.path.exists(staged): sys.exit("variant: %s is no C file of the base (c/x.c, pc/src/x.c)" % f)
        src = by.get(f) or open(staged).read()
        if src.count(old) != 1: sys.exit("variant: %r is %d times in %s" % (old, src.count(old), f))
        by[f] = src.replace(old, new)
    target = {f: "%s/obj/%s%s.o" % (base, "c_" if f.startswith("c/") else "", os.path.basename(f)[:-2]) for f in by}

    # the commands: what make would do if these files were new
    p = subprocess.run(make + ["-n"] + [x for f in by for x in ("-W", os.path.join(base, "s", f))], capture_output=True, text=True)
    lines = [shlex.split(l) for l in p.stdout.splitlines() if " -o " in l]
    command = {l[l.index("-o") + 1]: l for l in lines}
    link = command.get(base + "/dkc1_headless")
    if p.returncode or not link: sys.exit("variant: make names no link command: " + p.stderr.strip()[-300:])
    shutil.rmtree(out, ignore_errors=True)
    for f, src in by.items():
        if target[f] not in link or target[f] not in command: sys.exit("variant: %s is not linked" % f)
        mine, copy = os.path.join(out, os.path.basename(target[f])), os.path.join(out, f)
        os.makedirs(os.path.dirname(copy), exist_ok=True)
        open(copy, "w").write(src)
        subprocess.run([{target[f]: mine, os.path.join(base, "s", f): copy}.get(x, x) for x in command[target[f]]], check=True)
        link[link.index(target[f])] = mine
    exe = os.path.join(out, "dkc1_headless")
    link[link.index("-o") + 1] = exe
    subprocess.run(link, check=True)
    print(exe)


if __name__ == "__main__":
    main()
