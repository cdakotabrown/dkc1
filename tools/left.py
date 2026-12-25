#!/usr/bin/env python3
"""Which instructions of the listing are in no readable C: by area and routine, with the reason.

  tools/left.py                 the sums by area
  tools/left.py --area screens  the routines of an area that are not (wholly) in C, with the reason
  tools/left.py --all           every area's routines
  tools/left.py --claims FILE   what a C file says in comments that it holds, and what no NATIVE line compares of it
  tools/left.py --cover FILE ...   files of tools/ccheck.py --cover (a byte for each ROM offset)
  tools/left.py --c DIR         another folder of C than c/ (a build's copy)
  tools/left.py --coverage      writes docs/coverage.md from the same (two runs with the same cover files give the same file)
  tools/left.py --never screens the runs of instructions of an area (or of the C files whose name begins so) that no compared call has run

Each instruction of build/disasm.json gets the first of these that fits:
  native   it belongs to a routine with a NATIVE line, and (when a cover file is there) a compared call has run it: reached from the line's address without entering another routine (tools/ccheck.py's Extent; a
           `jmp` is followed, a `jsr` is not). Here the walk also stops at every address that some C calls with original(): what the C hands back to the
           original's code is not in C, even when the original reaches it by a jump. The same for jump_to() and jump_far() of c/frames.h. These are the instructions that ccheck compares.
  never    (with a cover file) it belongs to a routine with a NATIVE line, but no compared call has run it: C that stands there unproved. A number of its own
           for each area; `native` without a cover file counts both, and looks better than it is.
  compared not that, but the original's side of a compared call has run it: bit 8 in a file of tools/ccheck.py --cover (--cover FILE ..., default build/check/acc/cover_*.bin).
           The entries of jump tables that are cases in the C are found so: the original ran them, and the C had to give the same.
  comment  not that, but reached in the same way from an address that a comment of a C file gives as its own: `$BF8590` at the beginning of a comment, in
           a list of addresses that begins or ends one, or behind the head of a function. The C says that it holds them (a static function, an entry of a
           table); only the routine around it is compared. Comments that say "stays the original's", "not in C", "not ported", "does not come back" give nothing.
  range    not that, but inside a range `$BF845F-$BF84C9` that the comment at the top of a C file names as what the file holds. The weakest: read, not found.
  left     in no C. The reason is taken from the code: it waits (`wai`), sets the stack (`tcs`, `txs`), never returns (no rts, rtl, rti), nothing has
           ever run it (`?` in src/), C calls it with original(), a table names it, its area is still being written (cfg below).
The number that counts is `left` when all areas are done: 0, or each routine with a written reason in docs/frames.md.
A routine is what lies between two labels that are not `loc_`, or that a jsr, jsl or table names. Areas are the ranges of docs/PORT.md."""
import argparse, collections, glob, json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from disasm import OPS

# docs/PORT.md, "Parts": first match wins
AREAS = [
    ("kernel", [(0x808000, 0x808278), (0x80A202, 0x80A2DA), (0x80A8B7, 0x80A9A2), (0x80AF85, 0x80B01E), (0x80C11B, 0x80C225), (0x80C904, 0x80C91D)]),
    ("levelrun", [(0x808279, 0x80B5FF)]),
    ("screens", [(0x80B600, 0x80FFFF)]),
    ("ground", [(0x810000, 0x81FFFF), (0xB80000, 0xB8FFFF)]),
    ("loader", [(0xB90000, 0xB9FFFF), (0xBB0000, 0xBCFFFF), (0x8AB000, 0x8AFFFF)]),
    ("sound", [(0x8A0000, 0x8AAFFF)]),
    ("enemies1", [(0xB68000, 0xB6BFFF)]),
    ("enemies2", [(0xB6C000, 0xB6FFFF)]),
    ("objects", [(0xBF8000, 0xBF835F), (0xBE0000, 0xBEFFFF), (0xB50000, 0xB5FFFF), (0xBD0000, 0xBDFFFF)]),
    ("player", [(0xBF8360, 0xBFC5A4)]),
    ("things", [(0xBFC5A5, 0xBFFFFF)]),
]
RUNNING = {"objects", "player", "things", "ground", "enemies2"}        # still being written on 2026-12-24: their `left` is not final
# routines that are in C without a line or an address of their own: who says so
WRITTEN = {
    0x80A101: "inside glide_y (c/levelrun_camera.c), checked by the lead", 0x80A126: "inside glide_y (c/levelrun_camera.c), checked by the lead",
    0x80A138: "inside glide_y (c/levelrun_camera.c), checked by the lead",
}
NOT_MINE = re.compile(r"stays? the original|not in C|not ported|does not come back|do not come back|never comes back|left to the original", re.I)


def area_of(addr):
    for name, ranges in AREAS:
        if any(lo <= addr <= hi for lo, hi in ranges): return name
    return "other"


def cpu(off): return off | 0x800000 if off < 0x400000 else off
def rom(addr): return addr & 0x3FFFFF


class Listing:
    def __init__(self):
        d = json.load(open(os.path.join(game.ROOT, "build/disasm.json")))
        self.rom = open(os.path.join(game.DIR, game.ROM), "rb").read()
        self.size = {i[0]: i[1] for i in d["insns"]}
        self.unseen = {i[0] for i in d["insns"] if i[4]}
        self.labels = {int(k): v for k, v in d["labels"].items()}
        self.table_of = {}                                              # entry -> table
        for t, (_, entries) in d["tables"].items():
            for e in entries: self.table_of.setdefault(e, int(t))
        starts = {o for o, n in self.labels.items() if not n.startswith("loc_") and o in self.size} | {e for e in self.table_of if e in self.size}
        for o, n in self.size.items():
            name, mode = OPS[self.rom[o]][:2]
            v = int.from_bytes(self.rom[o + 1:o + n], "little")
            if name == "jsr" and mode == "abs": starts.add(o & ~0xFFFF | v)
            if name == "jsl": starts.add(rom(v))
        self.starts = sorted(s for s in starts if s in self.size)
        self.order = sorted(self.size)
        self.routine = {}
        import bisect
        for o in self.order:
            i = bisect.bisect_right(self.starts, o) - 1
            self.routine[o] = self.starts[i] if i >= 0 and self.starts[i] >> 16 == o >> 16 else o
        self.body = collections.defaultdict(list)
        for o in self.order: self.body[self.routine[o]].append(o)

    def name(self, o): return OPS[self.rom[o]][0]

    def extent(self, addr, stop=()):
        """tools/ccheck.py's Extent.of, which also ends at `stop` (but not at the start itself)."""
        first = rom(addr); todo, seen = [first], set()
        while todo:
            o = todo.pop()
            while o in self.size and o not in seen and (o == first or o not in stop):
                seen.add(o)
                name, mode = OPS[self.rom[o]][:2]
                n = self.size[o]
                v = int.from_bytes(self.rom[o + 1:o + n], "little")
                if mode == "rel8": todo.append(o + n + ((v ^ 0x80) - 0x80))
                if mode == "rel16" and name == "brl": todo.append(o & ~0xFFFF | (o + n + v) & 0xFFFF)
                if name == "jmp" and mode == "abs": todo.append(o & ~0xFFFF | v)
                if name in ("bra", "brl", "jmp", "jml", "rts", "rtl", "rti", "stp"): break
                o += n
        return seen


def comments(text):
    """(comment, the code before it on its line, is it the first comment of the file)"""
    out, first = [], True
    for m in re.finditer(r"/\*(.*?)\*/|//([^\n]*)", text, re.S):
        line = text[text.rfind("\n", 0, m.start()) + 1:m.start()]
        out.append((m.group(1) if m.group(1) is not None else m.group(2), line, first and not text[:m.start()].strip()))
        first = False
    return out


ADDR = r"\$([0-9A-F]{6})\b"


def read_c(folder, L):
    """NATIVE lines, original() calls, addresses and ranges that comments claim: each {rom offset: file}"""
    native, orig, claim, ranges = {}, collections.defaultdict(set), {}, []
    consts = {m.group(1): int(m.group(2), 16) for h in glob.glob(os.path.join(folder, "*.h")) for m in re.finditer(r"\b([A-Z][A-Z0-9_]+)\s*=\s*0x([0-9A-F]{6})\b", open(h).read())}
    for path in sorted(glob.glob(os.path.join(folder, "*.c"))):
        f = os.path.basename(path)
        if f.startswith("spc_"): continue                               # the sound CPU's program: another machine
        text = open(path).read()
        for m in re.finditer(r"^\s*NATIVE\(\s*0x([0-9A-Fa-f]+)", text, re.M): native[rom(int(m.group(1), 16))] = f
        for m in re.finditer(r"\boriginal\(\s*0x([0-9A-Fa-f]{6})\b", text): orig[rom(int(m.group(1), 16))].add(f)
        for m in re.finditer(r"\bjump_(?:to|far)\(\s*(\w+)", text):         # a routine that never returns hands over: the target is not this C
            t = consts.get(m.group(1)) or (int(m.group(1), 16) if re.match(r"0x[0-9A-Fa-f]{6}$", m.group(1)) else None)
            if t: orig[rom(t)].add(f)
        for c, before, top in comments(text):
            if top:
                for m in re.finditer(ADDR + r"\s*-\s*" + ADDR, c): ranges.append((int(m.group(1), 16), int(m.group(2), 16), f))
            for part in re.split(r"(?<=[.;])\s+|\n", c):                # a sentence of the comment
                if NOT_MINE.search(part): continue
                p = part.strip().lstrip("-= ").rstrip("-= ")
                heads = []
                m = re.match(r"((?:%s(?:\s*\([^)]*\))?\s*(?:,|and)?\s*)+)" % ADDR, p)         # $A, $B and $C at the beginning
                if m and not re.match(r"\s*-\s*\$", p[m.end():]): heads += re.findall(ADDR, m.group(1))
                m = re.search(r":\s*((?:%s\s*(?:,|and)?\s*)+)$" % ADDR, p)                    # ...: $A, $B at the end
                if m: heads += re.findall(ADDR, m.group(1))
                if re.search(r"\)\s*\{?\s*$", before) or re.search(r"^\s*(static|void|u8|u16|u32|bool|int)\b.*\)", before):   # behind the head of a function: all of them
                    heads += re.findall(ADDR, p)
                for h in heads:
                    o = rom(int(h, 16))
                    if o in L.size: claim.setdefault(o, f)
    return native, orig, claim, ranges


owner = {}      # ROM offset of an instruction -> the NATIVE address it belongs to


def classify(L, folder, covers=()):
    native, orig, claim, ranges = read_c(folder, L)
    ran = bytearray(0x400000)
    for c in covers:
        for i, b in enumerate(open(c, "rb").read()[:0x400000]):
            if b & 8: ran[i] = 1
    stop = set(orig) - set(native)
    cls, by = {}, {}
    owner.clear()
    for a, f in sorted(native.items()):
        for o in L.extent(a, stop | (set(native) - {a})):
            cls[o] = "native" if ran[o] or not covers else "nevercmp"; by[o] = f; owner[o] = a
    for o in L.order:
        if ran[o] and o not in cls: cls[o] = "compared"
    for a, f in sorted(claim.items()):
        if a in stop: continue                                         # the same C calls it as the original's: not held
        for o in L.extent(a, stop | set(native) | (set(claim) - {a})):
            if o not in cls: cls[o] = "comment"; by[o] = f
    for lo, hi, f in ranges:
        for o in L.order:
            if lo <= cpu(o) <= hi and o not in cls: cls[o] = "range"; by[o] = f
    for o in L.order: cls.setdefault(o, "left")
    return cls, by, native, orig, claim


def reason(L, r, offs, orig):
    names = [L.name(o) for o in L.body[r]]
    why = []
    if "wai" in names: why.append("waits (wai)")
    if "tcs" in names or "txs" in names: why.append("sets the stack")
    if not any(n in ("rts", "rtl", "rti") for n in names): why.append("no return in it")
    if "rti" in names: why.append("interrupt")
    if all(o in L.unseen for o in offs): why.append("never seen running")
    if r in orig: why.append("original() or jump_to() in " + ",".join(sorted(orig[r])))
    if r in L.table_of: why.append("entry of table $%06X" % cpu(L.table_of[r]))
    if area_of(cpu(r)) in RUNNING: why.append("area running")
    if cpu(r) in WRITTEN: why.insert(0, WRITTEN[cpu(r)])
    return "; ".join(why) or "NO REASON"


def native_names(folder):
    names = {}
    for f in sorted(glob.glob(os.path.join(folder, "*.c"))):
        for m in re.finditer(r"^\s*NATIVE\(\s*0x([0-9A-Fa-f]+)\s*,\s*(\w+)", open(f).read(), re.M): names[rom(int(m.group(1), 16))] = m.group(2)
    return names


def write_coverage(L, cls, by, native, names, covers, tab, order):
    """docs/coverage.md: nothing in it but what the listing, the C and the cover files give, in a fixed order"""
    import datetime
    if not covers: sys.exit("left.py --coverage: no cover file (tools/ccheck.py --cover FILE; default build/check/acc/cover_*.bin)")
    n_all = len(L.order); n_cmp = sum(1 for o in L.order if cls[o] in ("native", "compared"))
    day = datetime.date.fromtimestamp(max(os.path.getmtime(c) for c in covers)).isoformat()
    out = ["# What was compared", "Made by `tools/left.py --coverage`, never by hand. The kinds are explained at the top of the tool and in docs/frames.md.", "",
           "Compared: %d of %d decoded instructions, %.1f %%, on %s (the newest cover file), with `tools/ccheck.py <area> --cover FILE` (bit 8: ran on the original's side of a call that was compared)."
           % (n_cmp, n_all, 100.0 * n_cmp / n_all, day),
           "Cover files: " + ", ".join(os.path.relpath(c, game.ROOT) for c in covers) + ".", "",
           "| area | instructions | in a NATIVE routine and compared | in a NATIVE routine, never compared | compared as part of a caller | held by a comment only | in a file's range only | in no C |", "|---|---|---|---|---|---|---|---|"]
    for n in order:
        t = tab[n]
        if sum(t.values()): out.append("| %s | %d | %d | %d | %d | %d | %d | %d |" % (n, sum(t.values()), t["native"], t["nevercmp"], t["compared"], t["comment"], t["range"], t["left"]))
    per = collections.defaultdict(lambda: [0, 0])
    for o in L.order:
        if o in owner: per[owner[o]][1] += 1; per[owner[o]][0] += cls[o] == "native"
    out += ["", "## Functions", "Each routine with a NATIVE line: how many of its instructions a compared call has run.", "", "| function | ROM | compared n/m | by |", "|---|---|---|---|"]
    for adr in sorted(per):
        out.append("| %s | $%06X | %d/%d | %s |" % (names.get(adr, "?"), cpu(adr), per[adr][0], per[adr][1], "tools/ccheck.py, c/" + native[adr]))
    out += ["", "## Not compared", "Runs of instructions inside NATIVE routines that no compared call has run. Why: `?` in src/ means that nothing has ever run them, in the program or in the emulator;",
            "the others ran in a play but not in a compared call (the recordings and levels of the cover files do not get there, or the call was one that cannot be compared).", "",
            "| range | instructions | why |", "|---|---|---|"]
    run = []
    def flush():
        if run:
            unseen = sum(1 for o in run if o in L.unseen)
            out.append("| $%06X-$%06X %s | %d | %s |" % (cpu(run[0]), cpu(run[-1]), names.get(owner[run[0]], ""), len(run),
                       "never seen running" if unseen == len(run) else "ran in a play, not in a compared call" if not unseen else "%d never seen running, the others not in a compared call" % unseen))
        del run[:]
    last = None                                                         # a run: instructions that follow each other in the listing, of one routine
    for o in L.order:
        if cls[o] != "nevercmp" or (run and (last != run[-1] or owner[o] != owner[run[-1]])): flush()
        if cls[o] == "nevercmp": run.append(o)
        last = o
    flush()
    path = os.path.join(game.ROOT, "docs/coverage.md")
    open(path, "w").write("\n".join(out) + "\n")
    print("docs/coverage.md: %d of %d instructions compared, %d in NATIVE routines never compared" % (n_cmp, n_all, sum(1 for o in L.order if cls[o] == "nevercmp")))


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--area"); ap.add_argument("--all", action="store_true"); ap.add_argument("--claims"); ap.add_argument("--c", default=os.path.join(game.ROOT, "c"))
    ap.add_argument("--cover", nargs="*", default=None)
    ap.add_argument("--coverage", action="store_true"); ap.add_argument("--never", help="an area, or the beginning of a C file's name: its runs of instructions that no compared call has run")
    a = ap.parse_args()
    L = Listing()
    covers = a.cover if a.cover is not None else sorted(glob.glob(os.path.join(game.ROOT, "build/check/acc/cover_*.bin")))
    cls, by, native, orig, claim = classify(L, a.c, covers)
    names = native_names(a.c)
    if covers and not a.coverage: print("cover: " + " ".join(os.path.relpath(c, game.ROOT) for c in covers))
    if a.claims:
        f = os.path.basename(a.claims)
        for adr in sorted(c for c, g in claim.items() if g == f):
            ext = [o for o in L.extent(adr, set(native) | (set(claim) - {adr})) if cls[o] == "comment"]
            if ext: print("$%06X %-28s %3d instructions held by a comment only" % (cpu(adr), L.labels.get(adr, ""), len(ext)))
        return
    order = [n for n, _ in AREAS] + ["other"]
    tab = {n: collections.Counter() for n in order}
    for o in L.order: tab[area_of(cpu(o))][cls[o]] += 1
    if a.coverage: return write_coverage(L, cls, by, native, names, covers, tab, order)
    if a.never:                                                         # the runs of instructions of one area that no compared call has run, as docs/coverage.md lists them
        run, last, n = [], None, 0
        def flush():
            if run: print("$%06X-$%06X %-24s %3d  %s" % (cpu(run[0]), cpu(run[-1]), names.get(owner[run[0]], ""), len(run), "never seen running" if all(o in L.unseen for o in run) else "ran in a play" if not any(o in L.unseen for o in run) else "partly seen running"))
            del run[:]
        for o in L.order:
            mine = cls[o] == "nevercmp" and (area_of(cpu(o)) == a.never or by.get(o, "").startswith(a.never))
            if not mine or (run and (last != run[-1] or owner[o] != owner[run[-1]])): flush()
            if mine: run.append(o); n += 1
            last = o
        flush()
        print("%s: %d instructions inside NATIVE routines that no compared call has run" % (a.never, n))
        return
    print("%-9s %7s %7s %7s %8s %7s %7s %7s   of the left: %s" % ("area", "all", "native", "never", "compared", "comment", "range", "left", "never seen running, with a written reason"))
    tot = collections.Counter()
    for n in order:
        t = tab[n]
        if not sum(t.values()): continue
        unseen = sum(1 for o in L.order if area_of(cpu(o)) == n and cls[o] == "left" and o in L.unseen)
        known = sum(1 for o in L.order if area_of(cpu(o)) == n and cls[o] == "left" and cpu(L.routine[o]) in WRITTEN)
        print("%-9s %7d %7d %7d %8d %7d %7d %7d   %d, %d%s" % (n, sum(t.values()), t["native"], t["nevercmp"], t["compared"], t["comment"], t["range"], t["left"], unseen, known, "   (area running)" if n in RUNNING else ""))
        tot.update(t)
    print("%-9s %7d %7d %7d %8d %7d %7d %7d" % ("all", sum(tot.values()), tot["native"], tot["nevercmp"], tot["compared"], tot["comment"], tot["range"], tot["left"]))
    if not (a.area or a.all): return
    for n in order:
        if not a.all and n != a.area: continue
        rows = []
        for r in L.starts:
            if area_of(cpu(r)) != n: continue
            offs = [o for o in L.body[r] if cls[o] in ("left", "range")]
            if offs: rows.append((r, offs))
        never = collections.Counter(owner[o] for o in L.order if area_of(cpu(o)) == n and cls[o] == "nevercmp")
        if never:
            print("\n== %s: %d routines with a NATIVE line and instructions that no compared call has run, %d instructions" % (n, len(never), sum(never.values())))
            for adr, c in sorted(never.items()):
                all_ = sum(1 for o in L.order if owner.get(o) == adr)
                print("  $%06X %-26s %4d of %d  %s" % (cpu(adr), names.get(adr, ""), c, all_, native[adr]))
        print("\n== %s: %d routines with instructions that are in no C (or only in a file's range), %d instructions" % (n, len(rows), sum(len(o) for _, o in rows)))
        for r, offs in rows:
            part = "" if len(offs) == len(L.body[r]) else " of %d" % len(L.body[r])
            rng = sum(1 for o in offs if cls[o] == "range")
            print("  $%06X %-26s %4d%s%s: %s" % (cpu(r), L.labels.get(r, ""), len(offs), part, " (%d in a range of %s)" % (rng, by[offs[0]]) if rng else "", reason(L, r, offs, orig)))


if __name__ == "__main__":
    main()
