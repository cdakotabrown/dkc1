#!/usr/bin/env python3
"""Which bytes of the ROM the running game reads as data: the plays behind `tools/find_assets.py`.

  tools/data_watch.py build                     makes build/assets/watch/dkc1_watch: the PC program as last built by the area play, with a copy of bus.c, timing.c
                                                  and ppu.c that notes each read of ROM (1 the CPU, 2 DMA, 4 HDMA), and the translated code compiled again
                                                  so that the reading instruction is known. pc/src is not touched
  tools/data_watch.py play [--levels all|1,22] [--seeds 1] [--frames 4000] [--replays all|none|name,..] [--recs] [--part i/n] [--fresh]
                                                  plays in parity mode (the original's code alone) and ORs what was read into build/assets/romwatch.bin, with the
                                                  instruction that read each byte first (romwatch_reader.bin) and every different transfer by DMA
                                                  (romwatch_dma.txt: source, bytes, register, VRAM word address, instruction). romwatch.txt lists the plays
  tools/data_watch.py                           says how much was read

Nothing of this goes into git: build/ only."""
import argparse, glob, os, re, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game

ROOT = game.ROOT
OUT = os.path.join(ROOT, "build/assets")
EXE = os.path.join(OUT, "watch/dkc1_watch")
WATCH, RUNS = os.path.join(OUT, "romwatch.bin"), os.path.join(OUT, "romwatch.txt")
READER, DMAS = os.path.join(OUT, "romwatch_reader.bin"), os.path.join(OUT, "romwatch_dma.txt")
SIZE = 0x400000
ROM = os.path.join(game.DIR, game.ROM)

PATCHES = {     # file: [(text of pc/src, what stands there in the copy)]
    "cpu.h": [("#else\n#define PRE(pc)\n#endif", "#else\nextern uint32_t rom_watch_pc;\n#define PRE(pc) (rom_watch_pc = (pc))\n#endif")],
    "bus.c": [("""static inline const uint8_t *rom_at(uint8_t bank, uint16_t lo)
{
    return &snes.rom[(((uint32_t)(bank & 0x3F) << 16) | lo) % snes.rom_size];
}""", """uint8_t rom_watch_who = 1;
uint32_t rom_watch_pc;
static uint8_t rom_seen[0x400000];
static uint32_t rom_reader[0x400000];
static struct { uint32_t src, pc; uint16_t n, vaddr; uint8_t reg, used; } rom_dma[1 << 16];
void rom_watch_dma(uint32_t src, uint16_t n, uint8_t reg)          /* one line for each different transfer from ROM */
{
    uint32_t h = (src * 2654435761u ^ n * 40503u ^ reg ^ snes.vram_addr * 7919u) >> 16;
    if (src >> 16 == 0x7E || src >> 16 == 0x7F || (!(src & 0x400000) && !(src & 0x8000))) return;
    for (unsigned k = 0; k < 1 << 16; k++, h = (h + 1) & 0xFFFF) {
        if (!rom_dma[h].used) { rom_dma[h].used = 1; rom_dma[h].src = src; rom_dma[h].n = n; rom_dma[h].reg = reg; rom_dma[h].vaddr = snes.vram_addr; rom_dma[h].pc = rom_watch_pc; return; }
        if (rom_dma[h].src == src && rom_dma[h].n == n && rom_dma[h].reg == reg && rom_dma[h].vaddr == snes.vram_addr) return;
    }
}
static void rom_seen_write(void)
{
    const char *p = getenv("ROMWATCH");
    FILE *f = p ? fopen(p, "w") : NULL;
    if (!f) return;
    for (uint32_t at = 0; at < 0x400000; ) {
        uint32_t from = at++;
        if (!rom_seen[from]) continue;
        while (at < 0x400000 && rom_seen[at] == rom_seen[from] && rom_reader[at] == rom_reader[from]) at++;
        fprintf(f, "R %06X %X %X %06X\\n", (unsigned)from, (unsigned)(at - from), rom_seen[from], (unsigned)rom_reader[from]);
    }
    for (unsigned k = 0; k < 1 << 16; k++)
        if (rom_dma[k].used) fprintf(f, "D %06X %X %02X %04X %06X\\n", (unsigned)rom_dma[k].src, rom_dma[k].n, rom_dma[k].reg, rom_dma[k].vaddr, (unsigned)rom_dma[k].pc);
    fprintf(f, "END\\n");
    fclose(f);
}
static inline const uint8_t *rom_at(uint8_t bank, uint16_t lo)
{
    static int begun;
    uint32_t at = (((uint32_t)(bank & 0x3F) << 16) | lo) % snes.rom_size;
    if (!begun) { begun = 1; atexit(rom_seen_write); }
    if (!rom_seen[at]) rom_reader[at] = rom_watch_pc;
    rom_seen[at] |= rom_watch_who;
    return &snes.rom[at];
}""")],
    "timing.c": [("v = r[0] & 0x80 ? bbus_read(b) : bus_read(ea);",
                  "{ extern uint8_t rom_watch_who; rom_watch_who = 2; v = r[0] & 0x80 ? bbus_read(b) : bus_read(ea); rom_watch_who = 1; }"),
                 ("        uint16_t left = r[5] | r[6] << 8;\n        do {",
                  "        uint16_t left = r[5] | r[6] << 8;\n        { void rom_watch_dma(uint32_t, uint16_t, uint8_t); if (!(r[0] & 0x80)) rom_watch_dma((uint32_t)r[4] << 16 | r[2] | r[3] << 8, left, r[1]); }\n        do {")],
    "ppu.c": [("    uint8_t v = bus_read(*src);", "    extern uint8_t rom_watch_who; rom_watch_who = 4; uint8_t v = bus_read(*src); rom_watch_who = 1;"),
              ("        uint8_t next = bus_read(a);", "        extern uint8_t rom_watch_who; rom_watch_who = 4; uint8_t next = bus_read(a); rom_watch_who = 1;")],
}


def build(a):
    import shutil
    d = os.path.dirname(EXE)
    src = os.path.join(ROOT, a.source)
    if os.path.exists(d): shutil.rmtree(d)
    os.makedirs(d)
    shutil.copytree(os.path.join(src, "obj"), os.path.join(d, "obj")); shutil.copytree(os.path.join(src, "s"), os.path.join(d, "s"))
    inc = ["-Is/pc/src", "-Is/c", "-I" + os.path.join(ROOT, "pc/3rd/lakesnes")]
    for name, changes in PATCHES.items():
        p = os.path.join(d, "s/pc/src", name)
        text = open(p).read()
        for old, new in changes:
            if text.count(old) != 1: sys.exit("%s: the place to change was not found once" % name)
            text = text.replace(old, new)
        if name.endswith(".c") and "<stdlib.h>" not in text: text = "#include <stdio.h>\n#include <stdlib.h>\n" + text
        open(p, "w").write(text)
    # everything that has instructions of the game in it is compiled again: the hook before each of them is in cpu.h
    gen = sorted(glob.glob(os.path.join(ROOT, "build/pc/gen/*.c")))
    todo = [(["-O1", "-w", "-fno-strict-aliasing", "-fwrapv"], g, os.path.basename(g)[:-2]) for g in gen]
    todo += [(["-O2", "-g", "-Wall", "-Wno-unused", "-fno-strict-aliasing", "-fwrapv"], "s/pc/src/%s.c" % n, n) for n in ("bus", "timing", "ppu")]
    from concurrent.futures import ThreadPoolExecutor
    def one(t): subprocess.run(["nice", "gcc"] + t[0] + inc + ["-c", "-o", "obj/%s.o" % t[2], t[1]], cwd=d, check=True, timeout=1800)
    with ThreadPoolExecutor(2) as ex: list(ex.map(one, todo))
    subprocess.run(["nice", "gcc", "-o", "dkc1_watch"] + sorted(glob.glob(os.path.join(d, "obj/*.o"))) + ["-lm"], cwd=d, check=True, timeout=600)
    print("built", os.path.relpath(EXE, ROOT))


def jobs(a):
    """-> [(name, environment, arguments behind the ROM)]"""
    out = []
    lo, _, hi = a.seeds.partition("-")
    if a.levels != "none":
        levels = range(1, 230) if a.levels == "all" else [int(x) for x in a.levels.split(",")]
        for s in range(int(lo), int(hi or lo) + 1):
            out += [("level %d seed %d frames %d" % (l, s, a.frames), {"FRAMES": str(a.frames), "LEVEL": str(l), "SEED": str(s), "RIGHT": "1"}, []) for l in levels]
        if a.levels == "all": out.append(("attract frames 9000", {"FRAMES": "9000"}, []))
    if a.replays != "none":
        for p in sorted(glob.glob(os.path.join(ROOT, "build/lockstep/*.replay"))):
            n = os.path.basename(p)[:-7]
            if (a.replays == "all" and not re.match(r"room\d", n)) or n in a.replays.split(","): out.append(("replay " + n, {}, [p]))
    if a.recs:
        for p in sorted(glob.glob(os.path.join(ROOT, "build/play/*.rec"))): out.append(("recording " + os.path.basename(p)[:-4], {"REC": p, "FRAMES": "40000"}, []))
    if a.part:
        i, n = (int(x) for x in a.part.split("/"))
        out = out[i - 1::n]
    return out


def load():
    """-> who (a byte for each byte of the ROM: 1 CPU, 2 DMA, 4 HDMA), reader (the instruction that read it first), DMA transfers {(source, bytes, register, VRAM word address): instruction}, plays"""
    import array
    who = bytearray(open(WATCH, "rb").read()) if os.path.exists(WATCH) else bytearray(SIZE)
    reader = array.array("I")
    if os.path.exists(READER): reader.frombytes(open(READER, "rb").read())
    else: reader.frombytes(bytes(4 * SIZE))
    dma = {}
    if os.path.exists(DMAS):
        for line in open(DMAS):
            f = line.split()
            dma[(int(f[0], 16), int(f[1], 16), int(f[2], 16), int(f[3], 16))] = int(f[4], 16)
    runs = open(RUNS).read().splitlines() if os.path.exists(RUNS) else []
    return who, reader, dma, runs


def play(a):
    import array
    who, reader, dma, runs = (bytearray(SIZE), array.array("I", bytes(4 * SIZE)), {}, []) if a.fresh else load()
    clean = {k: v for k, v in os.environ.items() if k not in ("FRAMES", "LEVEL", "SEED", "RIGHT", "NATIVE", "HASH_EVERY", "REC")}
    todo = [j for j in jobs(a) if j[0] not in runs or a.again]
    for k, (name, env, behind) in enumerate(todo):
        with tempfile.NamedTemporaryFile(dir=OUT, prefix="watch") as f:
            try: p = subprocess.run(["nice", EXE, "--parity", ROM] + behind, env=dict(clean, ROMWATCH=f.name, **env), capture_output=True, text=True, timeout=a.timeout)
            except subprocess.TimeoutExpired: print("  %s: time limit" % name, flush=True); continue
            got = open(f.name).read().splitlines()
        if not got or got[-1] != "END": print("  %s: nothing was written (%s)" % (name, p.stderr.strip()[-150:]), flush=True); continue
        fresh = 0
        for line in got[:-1]:
            f = line.split()
            if f[0] == "R":
                at, n, w, pc = (int(x, 16) for x in f[1:])
                for i in range(at, at + n):
                    if not who[i]: reader[i] = pc; fresh += 1
                    who[i] |= w
            else: dma.setdefault((int(f[1], 16), int(f[2], 16), int(f[3], 16), int(f[4], 16)), int(f[5], 16))
        if name not in runs: runs.append(name)
        print("  %d/%d %s: %d bytes new%s" % (k + 1, len(todo), name, fresh, "; stopped: " + p.stderr.strip()[-100:] if p.returncode else ""), flush=True)
        if k % 20 == 19: save(who, reader, dma, runs)
    save(who, reader, dma, runs)
    report(who, dma, runs)


def save(who, reader, dma, runs):
    for path, data in ((WATCH, bytes(who)), (READER, reader.tobytes()), (DMAS, "".join("%06X %X %02X %04X %06X\n" % (k + (v,)) for k, v in sorted(dma.items())).encode()), (RUNS, ("\n".join(runs) + "\n").encode())):
        open(path + ".new", "wb").write(data); os.replace(path + ".new", path)


def report(who=None, dma=None, runs=None):
    if who is None: who, _, dma, runs = load()
    print("%d plays; bytes of the ROM read: %d (by the CPU %d, by DMA %d, by HDMA %d); %d different transfers by DMA" %
          (len(runs), sum(1 for x in who if x), sum(1 for x in who if x & 1), sum(1 for x in who if x & 2), sum(1 for x in who if x & 4), len(dma)))


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("what", nargs="?", default="report", choices=["build", "play", "report"])
    ap.add_argument("--source", default="build/play"); ap.add_argument("--levels", default="all"); ap.add_argument("--seeds", default="1"); ap.add_argument("--frames", type=int, default=4000)
    ap.add_argument("--replays", default="all"); ap.add_argument("--recs", action="store_true"); ap.add_argument("--part"); ap.add_argument("--fresh", action="store_true")
    ap.add_argument("--again", action="store_true"); ap.add_argument("--timeout", type=int, default=600)
    a = ap.parse_args()
    {"build": build, "play": play, "report": lambda a: report()}[a.what](a)


if __name__ == "__main__":
    main()
