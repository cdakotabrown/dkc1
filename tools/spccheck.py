#!/usr/bin/env python3
"""The sound CPU's driver in C (c/spc_*.c) against the original's code on the SPC700 of pc/3rd/lakesnes. docs/sound.md, "Checked by"

  tools/spccheck.py [test ...] [--seed n] [--seconds n]     tests: songs effects mixed changes invented scratch; none named = all
  tools/spccheck.py --faults                                one planted fault after the other, in a copy (--build FOLDER/plant): each has to be found
  tools/spccheck.py --songs 1,1A                            only these songs (hexadecimal) in `songs`
  tools/spccheck.py --build FOLDER ...                      builds in FOLDER/check and FOLDER/plant (default build/sound): two runs side by side each need one of their own.
                                                            The listing (build/sound/*.s, tools/spcdis.py) is only read

songs     each song from its start until all its channels have ended or gone round once more, loaded one after the other without a restart
effects   each effect on voices 0 to 7, while a song plays; those without an end are ended with effect 0
mixed     each song with effects at random times on random voices, often the same voice
changes   stops, changes of song, and the driver's messages $FC and $FD, which the game never sends, at random times
invented  songs and effects made up at random from all 49 commands with any values: what the game's own never do
scratch   no C: the original against itself with random bytes in $01-$06 between the rounds; shows that leaving them out hides nothing

Compared after each round of the program's loop: tools/spccheck.c says what, and what is left out. Exit code 1 if anything differs."""
import argparse, ctypes, pathlib, random, re, shutil, subprocess, sys, time

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import spcsong
import spcdis

ROM = spcsong.ROM
LOADER, DRIVER = spcdis.rom_block(ROM, 0x8AA342, 0x28), spcdis.rom_block(ROM, 0x8AA372, 0xD7B)
STOP, PLAY, PART, MONO = 0xFF, 0xFE, 0xFD, 0xFC
SOURCES = ["spc_driver.c", "spc_channel.c", "spc_commands.c"]


def build(out, src):
    out.mkdir(parents=True, exist_ok=True)
    so = out / f"spccheck_{time.time_ns()}.so"                      # a new name each time: a library of the same name would not be loaded again
    lake = ROOT / "pc/3rd/lakesnes"
    cmd = ["gcc", "-O2", "-g", "-std=gnu11", "-w", "-shared", "-fPIC", "-o", so, ROOT / "tools/spccheck.c", *[src / f for f in SOURCES], lake / "spc.c", lake / "statehandler.c", "-I", src, "-I", lake]
    subprocess.run(list(map(str, cmd)), check=True)
    lib = ctypes.CDLL(str(so))
    so.unlink()
    lib.chk_message.restype = ctypes.c_char_p
    lib.chk_seen.restype = ctypes.POINTER(ctypes.c_uint8 * 0x10000)
    lib.chk_ram.restype = ctypes.POINTER(ctypes.c_uint8 * 0x10000)
    return lib


class Differs(Exception): pass


class Pair:
    """the two machines, driven as the main processor does it"""
    def __init__(self, lib, scratch=0):
        self.lib, self.story, self.numbers = lib, [], bytearray(256)
        lib.chk_new(LOADER, len(LOADER), 0x04B8, scratch)
        self.number = 0
        self.load(DRIVER, 0x04E8)
        fx = spcsong.Block(spcsong.EFFECTS)
        self.load(fx.data, fx.to)

    def say(self, text): self.story = self.story[-12:] + [text]
    def fail(self): raise Differs(self.lib.chk_message().decode() + "  story: " + "; ".join(self.story))

    def load(self, data, to):
        self.say(f"load {len(data)} bytes to ${to:04X}")
        if self.lib.chk_load(bytes(data), len(data), to) != len(data): self.fail()
        self.number = self.lib.chk_ram(0).contents[0x04DE]

    def run(self, rounds):
        self.say(f"{rounds} rounds")
        if self.lib.chk_run(rounds) != rounds: self.fail()

    def message(self, command, value=0, rounds=1):
        self.number = (self.number ^ 0x80) | 1
        self.say(f"message {command:02X} {value:02X}")
        self.lib.chk_ports(self.number, command, value, 0)
        self.run(rounds)

    def samples(self, song):
        """the table of numbers as $8AB44F makes it: what other songs wrote stays"""
        for n, s in enumerate(spcsong.sample_list(spcsong.COMMON) + (spcsong.sample_list(0x8A0000 | spcsong.word(spcsong.at(spcsong.SONG_SAMPLES) + 2 * song)))): self.numbers[s] = n
        self.load(self.numbers[:255], 0x04E8)

    def begin(self, block, play=True):
        """a block of a song into the loader, and the driver started"""
        self.load(block[0], block[1])
        self.number = (self.number ^ 0x80) & 0x80
        self.say("start")
        self.lib.chk_ports(self.number, 0, 0xE8, 0x05)
        self.run(1)
        if play: self.message(PLAY)

    def song(self, n):
        self.say(f"song {n:02X}")
        self.samples(n)
        b = spcsong.Block(spcsong.long(spcsong.at(spcsong.SONGS) + 3 * n))
        self.begin((b.data, b.to))

    def stop(self): self.message(STOP)


def rounds_of(n):
    """ticks until every channel of the song has ended or begun its repeat a second time, by its slowest tempo"""
    _, channels, tempo, _ = spcsong.song(n)
    slow = min([tempo] + [int(t.split("$")[1], 16) for c in channels for t in c.lines.values() if t.startswith("tempo $")])
    return max(c.steps for c in channels) * 256 // slow + 300


def test_songs(lib, rnd, o):
    p, total = Pair(lib), 0
    for n in o.songs:
        p.song(n)
        r = rounds_of(n)
        p.run(r)
        total += r
        p.stop()
    return f"{len(o.songs)} songs, {total} ticks"


def test_effects(lib, rnd, o):
    fx = spcsong.effects()[1]
    p, count = Pair(lib), 0
    for voice in (3, 5) if o.quick else range(8):
        p.song(0x10 if voice % 2 else 0)
        for n, c in enumerate(fx):
            p.message(n, voice)
            p.run(min(c.steps * 256 // 160 + 10, 3000))
            count += 1
            if c.end.startswith("rep") or c.steps > 1800: p.message(0, voice, 8)
        p.stop()
    return f"{count} effects on {2 if o.quick else 8} voices"


def mixed(p, rnd, ticks):
    while ticks > 0:
        r = rnd.choice((1, 2, 3, rnd.randrange(60), rnd.randrange(400)))
        p.message(rnd.randrange(119), rnd.choice((4, 5, 5, 5, 6, 6, 7, rnd.randrange(8))), r + 1)
        ticks -= r + 1


def test_mixed(lib, rnd, o):
    p = Pair(lib)
    for n in range(27):
        p.song(n)
        mixed(p, rnd, 600 if o.quick else 8000)
        p.stop()
    return f"27 songs, {600 if o.quick else 8000} ticks each"


def test_changes(lib, rnd, o):
    p, songs = Pair(lib), 0
    for _ in range(15 if o.quick else 150):
        p.song(rnd.randrange(27))
        songs += 1
        for _ in range(rnd.randrange(4)):
            what = rnd.randrange(6)
            if what == 0: p.message(MONO, rnd.choice((0, 1, 200)), rnd.randrange(200) + 1)
            elif what == 1: p.message(PART, rnd.randrange(256), rnd.randrange(50) + 1)
            elif what == 2: p.message(PLAY, rnd.randrange(256), rnd.randrange(200) + 1)       # once more in the middle
            else: mixed(p, rnd, rnd.randrange(600))
        p.stop()
    # an effect before the song has been started: the original waits for a timer that stands still
    q = Pair(lib)
    q.samples(1)
    b = spcsong.Block(spcsong.long(spcsong.at(spcsong.SONGS) + 3))
    q.begin((b.data, b.to), play=False)
    q.message(5, 5)
    if not lib.chk_hangs(): raise Differs("an effect before the start does not hang")
    return f"{songs} changes of song; an effect before the start hangs both"


# ---- invented songs --------------------------------------------------------------------------------------------------------------
class Maker:
    """random but well-formed: every way through comes to a note before it comes round, no unknown command, no return without a call"""
    PLAIN = [n for n in range(1, 0x31) if n not in (3, 4, 5, 6, 7, 0x2B, 0x2C, 0x2D, 0x2E)]
    PARTS = 3

    def __init__(self, rnd, base):
        self.rnd, self.base, self.data, self.fix, self.at = rnd, base, bytearray(), [], {}

    def here(self): return self.base + len(self.data)
    def byte(self, *v): self.data += bytes(x & 0xFF for x in v)
    def ref(self, label): self.fix.append((len(self.data), label)); self.byte(0, 0)
    def label(self, name): self.at[name] = self.here()
    def value(self):
        r = self.rnd
        return r.choice((0, 1, 2, 3, 0x7F, 0x80, 0xFF, r.randrange(256), r.randrange(256), r.randrange(16)))

    def lengths(self):
        """say how long notes are; returns how many bytes stand behind a note"""
        r = self.rnd
        wide = r.random() < 0.4
        self.byte(0x2B if wide else 0x2C)
        self.byte(7)
        if r.random() < 0.6: return 2 if wide else 1
        low = r.choice((0, 1, 2, 3, r.randrange(40)))
        self.byte(6, *([r.choice((0, 0, 1))] if wide else []), low)
        if low: return 0
        return 2 if wide else 1

    def note(self, behind):
        r = self.rnd
        self.byte(r.choice((0x80, 0x81, 0xBD, 0xBE, 0xFF, r.randrange(0x80, 0x100), r.randrange(0x8C, 0xB0), r.randrange(0x8C, 0xB0))))
        if behind == 2: self.byte(r.choice((0, 0, 0, 1)))
        if behind: self.byte(r.choice((0, 1, 2, 3, 4, r.randrange(30), r.randrange(30))))

    def row(self, items, depth, behind):
        r = self.rnd
        for _ in range(items):
            x = r.random()
            if x < 0.42: self.note(behind)
            elif x < 0.86:
                n = r.choice(self.PLAIN)
                size = sum(2 if f == "a" else 1 for f in spcsong.COMMANDS[n][1])
                args = [self.value() for _ in range(size)]
                if n == 0x2A: args = [r.choice((0x20, 0x3C, 0x64, 0xFF))]           # a clock that leaves the driver time for its work
                if n in (0x0B,): args = [r.choice((0, 1, 40, 128, 200, 255))]
                if n == 0x29: args = [r.choice((0, 0, 0, 1, 7, 255))]
                self.byte(n, *args)
            elif x < 0.93 and depth < 4 and self.subs[depth]:
                self.byte(4, r.choice((1, 1, 2, 3)))
                self.ref(r.choice(self.subs[depth]))
                behind = self.lengths()                 # the called part has changed them
            elif x < 0.96: self.byte(0x2E, r.randrange(self.PARTS))
            else: behind = self.lengths()
        return behind

    def make(self, starts, head):
        r = self.rnd
        self.subs = [[("sub", d, i) for i in range(3)] for d in range(4)] + [[]]
        for k in range(starts): self.ref(("start", k))
        self.byte(*head)
        for d in range(4):
            for name in self.subs[d]:
                self.label(name)
                self.row(r.randrange(1, 6), d + 1, self.lengths())
                self.byte(5)
        for k in range(starts):
            self.label(("start", k))
            self.byte(0x13, r.choice((0, 0, 12, 0xF4)), 1, r.randrange(70), 2, self.value(), self.value(), 0x10, self.value(), self.value())
            self.label(("round", k))
            b = self.row(r.randrange(4, 16), 0, self.lengths())
            self.note(b)
            x = r.random()
            if x < 0.4: self.byte(0)
            elif x < 0.7: self.byte(3); self.ref(("round", k))
            else:                                       # by the number of the part
                self.byte(0x2D)
                for i in range(self.PARTS): self.ref(("part", k, i))
                for i in range(self.PARTS):
                    self.label(("part", k, i))
                    self.note(self.row(r.randrange(1, 6), 0, self.lengths()))
                    if i == 0: self.byte(0)
                    else: self.byte(3); self.ref(("round", k))
        for pos, label in self.fix: self.data[pos:pos + 2] = self.at[label].to_bytes(2, "little")
        return bytes(self.data)


def test_invented(lib, rnd, o):
    p, songs, until = Pair(lib), 0, time.time() + o.seconds
    while time.time() < until:
        while len(song := Maker(rnd, 0x12A0).make(8, (rnd.choice((rnd.randrange(1, 256), 255, 160, 128)), rnd.choice((160, 255, rnd.randrange(1, 256)))))) > 0x2380 - 0x12A0: pass
        while len(fx := Maker(rnd, 0x2380).make(12, ())) > 0x0E80: pass
        p.load(rnd.randbytes(255), 0x04E8)
        p.load(fx, 0x2380)
        p.begin((song, 0x12A0))
        songs += 1
        p.say(f"invented song {songs}")
        for _ in range(12):
            x = rnd.random()
            if x < 0.1: p.message(MONO, rnd.randrange(2), rnd.randrange(60) + 1)
            elif x < 0.2: p.message(PART, rnd.randrange(Maker.PARTS), rnd.randrange(60) + 1)
            elif x < 0.7: p.message(rnd.randrange(12), rnd.randrange(8), rnd.randrange(150) + 1)
            else: p.run(rnd.randrange(600) + 1)
        p.stop()
    return f"{songs} invented songs with 12 effects each"


def test_scratch(lib, rnd, o):
    p = Pair(lib, scratch=rnd.randrange(1, 1 << 30))
    for n in range(27):
        p.song(n)
        mixed(p, rnd, 4000)
        p.stop()
    return "the original twice, 27 songs with effects"


TESTS = {"songs": test_songs, "effects": test_effects, "mixed": test_mixed, "changes": test_changes, "invented": test_invented, "scratch": test_scratch}


def instructions():
    """addresses of the original's instructions, from the listing of tools/spcdis.py"""
    out = {}
    for f in ("loader", "driver"):
        path = ROOT / f"build/sound/{f}.s"
        if not path.exists(): sys.exit("no listing: run tools/spcdis.py first")
        for line in path.read_text().splitlines():
            m = re.match(r"^    (?!\.)(.*?)\s*; ([0-9A-F]{4})  ", line)
            if m: out[int(m[2], 16)] = m[1]
    return out


# file, text, instead: small ones, as a slip of the pen would be
FAULTS = [
    ("spc_driver.c", "sum > 0xFF ? 0x80 : 0", "sum > 0xFE ? 0x80 : 0"), ("spc_driver.c", "StepsLow(c) = 2; ", "StepsLow(c) = 1; "), ("spc_driver.c", "FadeAmount == 0xFF || ", ""),
    ("spc_driver.c", "volume > FadeAmount ?", "volume >= FadeAmount + 1 && volume < 0x80 ?"), ("spc_driver.c", "TIMER1_TARGET, 200", "TIMER1_TARGET, 201"), ("spc_driver.c", "FineTune(c) = 0;\n        Transpose(c) = 0;", "Transpose(c) = 0;"),
    ("spc_channel.c", "SlideWait(c) = 1; ", "SlideWait(c) = SlideInterval(c); "), ("spc_channel.c", "* much) >> 2;", "* much) >> 3;"), ("spc_channel.c", "left == 0 || left == 0xFF", "left == 0"),
    ("spc_channel.c", "VibratoLeft(c) = VibratoHalf(c) >> 1;", "VibratoLeft(c) = VibratoHalf(c);"), ("spc_channel.c", "    if (Taken(c)) return;\n    chip(voice", "    chip(voice"), ("spc_channel.c", "left == 1 && StepsHigh(c) == 0 && ", "left == 1 && "),
    ("spc_commands.c", "EchoOn(c - 8)", "EchoOn(c)"), ("spc_commands.c", "(left + right) >> 1", "(left + right + 1) >> 1"), ("spc_commands.c", "NoiseClock | EchoLocked", "NoiseClock"),
    ("spc_commands.c", "chip(MAIN_LEFT, operand(c, 1)); ", "chip(MAIN_LEFT, Mono ? mean(operand(c, 1), operand(c, 2)) : operand(c, 1)); "), ("spc_commands.c", "{ swing_down, 5 }", "{ swing_down, 6 }"), ("spc_commands.c", "2 * Part + 1", "2 * Part + 3"),
]


def faults(o):
    missed = 0
    todo = o.only or range(len(FAULTS))
    for k in todo:
        name, old, new = FAULTS[k]
        src = o.build / "plant"
        shutil.rmtree(src, ignore_errors=True)
        src.mkdir(parents=True)
        for f in SOURCES + ["spc_driver.h"]: shutil.copy(ROOT / "c" / f, src)
        text = (src / name).read_text()
        if text.count(old) != 1: sys.exit(f"fault {k}: {text.count(old)} places in {name}: {old}")
        (src / name).write_text(text.replace(old, new))
        lib, found = build(o.build / "check", src), []
        for test in ("songs", "effects", "mixed", "changes", "invented"):
            try: TESTS[test](lib, random.Random(o.seed), argparse.Namespace(songs=[0, 5, 0x15], seconds=4, seed=o.seed, quick=True))
            except Differs as e: found.append(test)
        missed += not found
        print(f"{'found' if found else 'MISSED'}  {name}: {old.strip()!r} -> {new.strip()!r}: by {' '.join(found) or 'nothing'}", flush=True)
    print(f"{len(todo) - missed} of {len(todo)} planted faults found")
    return 1 if missed else 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("tests", nargs="*")
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--seconds", type=int, default=20, help="how long to invent songs")
    p.add_argument("--songs", type=lambda t: [int(x, 16) for x in t.split(",")], default=list(range(27)))
    p.add_argument("--faults", action="store_true")
    p.add_argument("--quick", action="store_true", help="shorter: what --faults uses")
    p.add_argument("--only", type=lambda t: [int(x) for x in t.split(",")], help="with --faults: only these, by number from 0")
    p.add_argument("--build", type=lambda t: pathlib.Path(t).resolve(), default=ROOT / "build/sound", help="the folder to build in (default build/sound)")
    p.add_argument("--missing", action="store_true", help="list the instructions that never ran")
    o = p.parse_args()
    if o.faults: return faults(o)
    unknown = [t for t in o.tests if t not in TESTS]
    if unknown: sys.exit(f"no such test: {' '.join(unknown)}")
    lib = build(o.build / "check", ROOT / "c")
    bad, code, all_seen = 0, instructions(), set()
    old = [0] * 10
    for name in o.tests or TESTS:
        t = time.time()
        try: result, ok = TESTS[name](lib, random.Random(o.seed), o), True
        except Differs as e: result, ok = str(e), False
        bad += not ok
        s = (ctypes.c_long * 10)()
        lib.chk_stats(s)
        seen = {a for a in code if lib.chk_seen().contents[a]}
        all_seen |= seen
        d = [s[i] - old[i] for i in range(10)]
        old = list(s)
        print(f"{'OK  ' if ok else 'FAIL'} {name}: {result}: {d[0]} rounds, {d[1]} writes equal, {d[9]} notes begun; {d[3]} of {d[2] + d[3]} ticks lost; {d[5]} of {d[4]} key-offs overwritten within 64 cycles; {time.time() - t:.0f} s", flush=True)
    print(f"{len(all_seen)} of {len(code)} instructions of the original ran in rounds without a difference; longest round {s[7]} cycles, stack down to $01{s[8]:02X}")
    if o.missing or len(code) - len(all_seen) < 12:
        for a in sorted(set(code) - all_seen): print(f"  never: {a:04X}  {code[a]}")
    print("all equal" if not bad else f"{bad} tests differ")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
