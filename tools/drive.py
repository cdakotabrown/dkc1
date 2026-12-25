"""Not a command: the class behind tools/mk_recs.py. Makes recordings of buttons (docs/play.md) with our own program, by its PLAY=1 exchange: hold buttons, look at memory, decide.
Writes nothing but buttons. tools/play.py searches for a way through a level; this is for a way that is known.

   from drive import Drive;  g = Drive(exe, {"name": (address, bytes), ...});  g.hold(pads, n);  g.until(lambda o: ..., pads, limit);  g.tap(pads);  g.write(path, tail)
The answers' logic frame numbers say how long each stretch was really held; that is what is written."""
import os, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
ROOT = game.ROOT
B, Y, SELECT, START, UP, DOWN, LEFT, RIGHT, A, X, L, R = 0x8000, 0x4000, 0x2000, 0x1000, 0x0800, 0x0400, 0x0200, 0x0100, 0x0080, 0x0040, 0x0020, 0x0010

class Drive:
    def __init__(self, exe, watch, pads=1, level=-1):
        self.names = list(watch); self.watch = watch; self.pads = pads; self.level = level
        env = dict(os.environ, PLAY="1", PADS=str(pads), SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
        if level >= 0: env["LEVEL"] = str(level)
        self.p = subprocess.Popen(["nice", os.path.join(ROOT, exe), "--enhanced", os.path.join(game.DIR, game.ROM)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
        self.way = []; self.o = None
        self.logic = self.answer()["logic"]; self.first = self.logic
        assert self.say("W " + " ".join("%X:%d" % watch[n] for n in self.names)) == "OK"
    def answer(self):
        while True:
            l = self.p.stdout.readline()
            if not l: raise RuntimeError("the program ended")
            if l.startswith("F "): break
        f = l.split(); o = {"logic": int(f[1]), "video": int(f[2])}; hx = bytes.fromhex(f[3]) if len(f) > 3 and len(f[3]) > 1 and all(c in "0123456789ABCDEF" for c in f[3]) else b""; at = 0
        for n in (self.names if hx else []):
            k = self.watch[n][1]; o[n] = int.from_bytes(hx[at:at + k], "little"); at += k
        self.o = o; return o
    def say(self, line):
        self.p.stdin.write(line + "\n"); self.p.stdin.flush(); return self.p.stdout.readline().strip()
    def hold(self, p1, n=1, p2=None):
        if p2 is None: p2 = 0
        self.p.stdin.write("R %d %X %X\n" % (n, p1, p2)); self.p.stdin.flush()
        o = self.answer(); held = o["logic"] - self.logic; self.logic = o["logic"]
        if self.way and self.way[-1][:2] == (p1, p2): self.way[-1] = (p1, p2, self.way[-1][2] + held)
        else: self.way.append((p1, p2, held))
        return o
    def until(self, cond, p1=0, limit=3000, p2=None, step=1):
        o = self.o
        for _ in range(0, limit, step):
            o = self.hold(p1, step, p2)
            if cond(o): return o
        raise RuntimeError("not reached in %d frames: %s" % (limit, {k: hex(v) for k, v in o.items()}))
    def tap(self, p1, gap=2, p2=None):
        self.hold(p1, 2, p2); return self.hold(0, gap, 0)
    def write(self, path, tail=60):
        with open(path, "w") as f:
            f.write("DKC1PLAY LEVEL %d TAIL %d PADS %d\n" % (self.level, tail, self.pads))
            for p1, p2, n in self.way: f.write("%X %X %d\n" % (p1, p2, n))
        self.p.stdin.write("Q\n"); self.p.stdin.flush(); self.p.wait(timeout=20)
        print("%s: %d logic frames, first answer at logic frame %d" % (os.path.relpath(path, ROOT), sum(w[2] for w in self.way), self.first))
