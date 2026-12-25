#!/usr/bin/env python3
"""Finds its own way through a level and writes it down as a recording of buttons (docs/play.md).

  tools/play.py --level 22 [--seconds 50] [--seed 1] [--name level22] [--exe build/play/dkc1_headless]
  tools/play.py --game [--seconds 500]   the game as it is, from power-on: goes on from build/play/game.rec
  tools/play.py --check level22          plays build/play/level22.rec in the program and says what it reached

The search runs on the headless program (PLAY=1, pc/src/main.c), which can keep and restore the whole machine at the end of a logic frame. It tries
buttons from places it has reached, keeps what gets to a new place, and goes back when a place leads nowhere (after "Go-Explore": cells of 32 x 32
pixels, the newest ones tried most, those that were tried often less). It reads the game's memory as docs/player.md and docs/objects.md describe it
(place, state, lives, the level's mark) and writes NOTHING but buttons: the recording build/play/<name>.rec holds one pad value for each logic frame
from power-on (the level is the one LEVEL= puts in at $8082AF, as `room:n` of tools/pclockstep.py; -1 = none, the game as it is). Its WANT line says
what it claims: tools/pclockstep.py --scenario play:<name> plays the same buttons in Mesen2 and compares all memory, the beam and that claim.
A search that is stopped writes the way to the newest place into build/play/<name>.part.rec; the next one plays that again and goes on from the places along it."""
import argparse, json, os, random, signal, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import playmap, playzones

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "build/play")
ROM = os.path.join(ROOT, "baserom/game.sfc")
B, Y, SELECT, START, UP, DOWN, LEFT, RIGHT, A, X, L, R = 0x8000, 0x4000, 0x2000, 0x1000, 0x800, 0x400, 0x200, 0x100, 0x80, 0x40, 0x20, 0x10
LEVEL_FRAME, MAP_FRAME = 0x80A9, 0xE677          # $1C inside the wai (in tools/lua/steps.lua, one instruction earlier, a level still has $A98E there)
# what an answer shows: (address, bytes)
WATCH = [(0x1C, 2), (0x3E, 2), (0x51A, 2), (0x56F, 2), (0x575, 2), (0x579, 2), (0x512, 4), (0x1E2B, 2), (0xB1B, 4), (0xBC3, 4), (0xE8B, 4), (0xEF3, 4),
         (0x102B, 4), (0x1633, 4), (0x16AD, 4), (0x16F5, 4), (0x583, 0xE6), (0x1E15, 2), (0x10D3, 4), (0x1503, 2), (0xD4F, 2), (0x1E11, 2), (0x1E0F, 2), (0x1539, 2), (0x0B25, 2), (0x1E1B, 2), (0x1E21, 2), (0x1E17, 2)]
DEAD = {0x0B, 0x3B, 0x4B}                        # states of a Kong that end in a lost life
AIR = {0x01, 0x0F, 0x15, 0x1A, 0x28, 0x2A, 0x07, 0x19, 0x2C, 0x40, 0x48, 0x03, 0x04, 0x0D, 0x0E, 0x09, 0x0A, 0x54, 0x39, 0x3A, 0x10}     # no place to go on from
# the bosses: (word, value): the animation of the boss's object (type $70 in slot $0A, ObjAnimNumber $10D1) that begins when he is hit; on the ship (104) his
# ObjContact ($11A1, slot $0C) going to 0. Seen in the forced fights of tools/pclockstep.py (beat:n) with build/scratch/play/boss_study.py. The search counts how
# often that happened and takes it for the way made.
BOSS = {224: (0x10DB, 0x195), 226: (0x10DB, 0x195), 225: (0x10DB, 0x1A2), 228: (0x10DB, 0x1A2), 229: (0x10DB, 0x19A), 104: (0x1539, 5)}     # 104: the king (slot $0C) goes from stage 4 to 5 when he takes a hit (c/enemies2_king.c)
CRANKY_FRAME = 0xEE54
LEAVING = {0x1B, 0x1D, 0x1E, 0x49, 0x44, 0x4E, 0x4F, 0x50, 0x3F}        # on the way out of a level or room
WATER = {0x2B, 0x30, 0x4C, 0x4D}
ROPE = {0x25, 0x26, 0x2F}
IN_BARREL = 0x29                                 # in a barrel that shoots (docs/player.md)


class Hang(Exception): pass                     # the program computes and does not come to the end of a logic frame


def _alarm(sig, frame): raise Hang()


class Obs:
    drum = False
    def __init__(self, line):
        f = line.split()
        if len(f) != 5 or f[0] != "F": raise EOFError("the program said: " + line[:200])
        self.logic, self.video, self.hits = int(f[1]), int(f[2]), int(f[4])
        b, at, self.m = bytes.fromhex(f[3]), 0, {}
        for a, n in WATCH:
            for i in range(n): self.m[a + i] = b[at + i]
            at += n
        w = self.w
        self.screen, self.room, self.bright, self.lives = w(0x1C), w(0x3E), w(0x51A) & 0xFF, w(0x575)
        self.k = 4 if w(0x56F) == 2 else 2                              # the object that is played
        k = self.k
        self.x, self.y, self.vx, self.vy = w(0xB19 + k), w(0xBC1 + k), w(0xE89 + k), w(0xEF1 + k)
        self.state, self.gap, self.anim = w(0x1029 + k), w(0x1631 + k), w(0x10D1 + k)
        self.two = w(0x579) & 1
        self.animal = w(0x512 + k - 2) != 0
        self.carries = w(0x16F5 + k - 2) != 0
        self.zone = w(0x1E0F)                                           # the camera's zone, twice its number (docs/ground.md "Camera zones")
        self.passage = w(0x1E11) & 1                                    # the Kong is in a rectangle that changes the camera (type $5D, docs/enemies1.md)
        self.inlevel = self.screen == LEVEL_FRAME and self.bright == 0x0F
        self.dead = self.state in DEAD or (self.state == 0x11 and self.anim == 0x10)
        # a place to go on from. State 0 (walking) stays while a Kong falls off an edge: on the ground SpeedY is $FD00, in the fall it goes down to $F800 (seen in
        # level 18, where the nearest places to the end were all in the fall into a pit)
        self.falls = self.state not in WATER and self.state not in ROPE and self.state not in (IN_BARREL, 0x2E) and 0x8000 <= self.vy < 0xFE00 and self.vy != 0xFD00       # $2E: in the mine cart, which runs downhill
        self.firm = self.state not in AIR and not self.falls
        # $1E17 HitsInARow: enemies jumped on without touching the ground. Going up after such a bounce is a place to go on from, although in the air: a pit
        # that is crossed on flying enemies (level 47, x $7684) cannot be crossed in one round
        self.bounces = w(0x1E17)
        if self.bounces and self.state in AIR and self.vy < 0x8000 and not self.dead: self.firm = True
        self.fuel, self.lamp = w(0x1E1B), w(0x1E21)                     # Fuel of the platform in level 48 (drums of type $5C fill it; empty, it falls); LampTime
        if Obs.drum:                                                    # boss 227 is not hit himself: his ObjOwn6 ($14F9, slot $0A) counts the rounds, 1 to 5
            self.hits = w(0x1503) if w(0xD4F) == 0x70 else 9 if w(0x579) & 0x2000 else 0

    def w(self, a): return self.m[a] | self.m[a + 1] << 8
    def mark(self, level): return self.m[0x583 + level]
    def cell(self): return (self.room, self.x >> 5, self.y >> 5, self.animal, self.hits)
    def __str__(self):
        return "frame %d room %02X x %04X y %04X state %02X lives %d%s%s%s" % (self.logic, self.room, self.x, self.y, self.state, self.lives, " two" if self.two else "",
                                                                        " animal" if self.animal else "", " hits %d" % self.hits if self.hits else "")


class Game:
    def __init__(self, exe, level, pads=1):
        env = dict(os.environ, PLAY="1", PADS=str(pads))
        if level >= 0: env["LEVEL"] = str(level)
        self.p = subprocess.Popen(["nice", exe, "--parity", ROM], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True, env=env)
        self.frames, self.kept = 0, {}
        first = self.p.stdout.readline()                    # the answer after the first logic frame
        self.say("W " + " ".join("%X:%d" % w for w in WATCH))
        self.say("T " + " ".join("%X" % x for x in sorted(DEAD | LEAVING)))
        self.first = Obs(first.split()[0] + " " + " ".join(first.split()[1:3]) + " " + "00" * sum(n for _, n in WATCH) + " 0")
        self.logic = self.first.logic

    def say(self, line):
        self.p.stdin.write(line + "\n"); self.p.stdin.flush()
        r = self.p.stdout.readline().strip()
        if not r: raise EOFError("the program has stopped (%s)" % line)
        return r

    # both answer with what the game shows then, and note in `pads` how long the buttons were really held: (pad 1, pad 2, logic frames)
    swap = False                 # the search's pad goes to port 2 (two players: the second player plays)
    def run(self, n, p1=0, p2=0, pads=None):
        if self.swap: p1, p2 = p2, p1
        o = Obs(self.say("R %d %X %X" % (n, p1, p2)))
        if pads is not None: pads.append((p1, p2, o.logic - self.logic))
        self.frames += o.logic - self.logic; self.logic = o.logic
        return o

    def load(self, k, n, p1=0, p2=0, pads=None):
        if self.swap: p1, p2 = p2, p1
        o = Obs(self.say("L %d %d %X %X" % (k, n, p1, p2)))
        if pads is not None: pads.append((p1, p2, o.logic - self.kept[k]))
        self.frames += o.logic - self.kept[k]; self.logic = o.logic
        return o

    def save(self, k): assert self.say("S %d" % k) == "OK"; self.kept[k] = self.logic

    def batch(self, load, o, steps, pads):
        """steps (frames, pad 1, pad 2, slot or -1) in one exchange, from the machine in slot `load` (-1: from here); o: what the game showed there.
        Answers [(Obs, slot, how many entries pads had then)] for the steps that ran, and whether it stopped early; the slots of steps that ran to their end hold the machine"""
        if self.swap: steps = [(st[0], st[2], st[1], st[3]) for st in steps]
        self.p.stdin.write("B %d %d %d %s\n" % (load, o.lives, o.two, " ".join("%d %X %X %d" % st for st in steps))); self.p.stdin.flush()
        if load >= 0: self.logic = self.kept[load]
        got = []
        signal.signal(signal.SIGALRM, _alarm)
        t0 = time.time()
        while True:
            signal.alarm(300)                               # a step is 30 frames at most: minutes without an answer is a game that does not get to its wai
            r = self.p.stdout.readline().strip()
            signal.alarm(0)
            if not r: raise EOFError("the program has stopped (B)")
            if r in (".", "!"): break
            ob = Obs(r)
            st = steps[len(got)]
            pads.append((st[1], st[2], ob.logic - self.logic))
            self.frames += ob.logic - self.logic; self.logic = ob.logic
            got.append((ob, st[3], len(pads)))
        if time.time() - t0 > 5: print("slow: %.0f s for %s from slot %d -> %s" % (time.time() - t0, steps, load, "; ".join(str(x[0]) for x in got)), flush=True)
        if r == "!": got[-1] = (got[-1][0], -1, len(pads))
        for ob, slot, _ in got:
            if slot >= 0: self.kept[slot] = ob.logic
        return got, r == "!"

    def drop_many(self, ks):
        if ks: self.say("D " + " ".join(map(str, ks)))
    def drop(self, k): self.say("D %d" % k)
    def close(self):
        try: self.p.stdin.write("Q\n"); self.p.stdin.flush(); self.p.wait(timeout=5)
        except Exception: self.p.kill()


class Node:                         # a piece of the way: the pads since the node before
    __slots__ = ("parent", "pads", "id", "wp")
    def __init__(self, parent, pads): self.parent, self.pads, self.id, self.wp = parent, pads, None, parent.wp if parent else frozenset()      # wp: the camera zones the way has led through
    def way(self):
        parts, n = [], self
        while n: parts.append(n.pads); n = n.parent
        return [p for part in reversed(parts) for p in part]


class Cell:
    __slots__ = ("key", "node", "slot", "obs", "tries", "born", "found")
    def __init__(self, key, node, slot, obs, born): self.key, self.node, self.slot, self.obs, self.tries, self.born, self.found = key, node, slot, obs, 0, born, 0


def write_rec(path, level, pads, tail, want, players=1):
    lines, last = ["DKC1PLAY LEVEL %d TAIL %d PADS %d" % (level, tail, players)], None
    if want: lines.append("WANT " + want)
    for p in pads:                  # (pad 1, pad 2, frames)
        if last and last[0] == p[0] and last[1] == p[1]: last[2] += p[2]
        else:
            last = [p[0], p[1], p[2]]; lines.append(last)
    open(path + ".tmp", "w").write("\n".join(l if isinstance(l, str) else "%X %X %d" % tuple(l) for l in lines) + "\n")
    os.replace(path + ".tmp", path)


def read_way(path):
    """the pads of a recording: [(pad 1, pad 2, logic frames)]"""
    return [(int(f[0], 16), int(f[1], 16), int(f[2])) for f in (l.split() for l in open(path).read().splitlines()[1:]) if len(f) == 3 and f[0] != "WANT"]


def cut(way, skip):
    """a way without its first `skip` logic frames"""
    out = []
    for p1, p2, n in way:
        if skip >= n: skip -= n; continue
        out.append((p1, p2, n - skip)); skip = 0
    return out


class Search:
    def __init__(self, a):
        self.a, self.rng = a, random.Random(a.seed)
        self.g = Game(a.exe, a.level, 2 if getattr(a, "two", "") else 1)
        self.cells, self.order, self.free, self.born = {}, [], list(range(a.slots - 1, 0, -1)), 0
        self.expansions = self.deaths = 0
        self.goals, self.level, self.lives, self.busy, self.wander, self.ways, self.water = {}, a.level, 0, None, False, {}, None
        self.home, self.banned, self.steep, self.fuelled, self.lamps = None, set(), {}, False, False
        self.phase, self.best, self.best_at = False, None, time.time()

    # ---- the way in: as `room:n` of tools/pclockstep.py: Start again and again until the level's frames run, then until the picture is bright
    def prelude(self):
        t, o = 0, self.g.first
        pads = [(0, 0, o.logic - 1)]
        while o.screen != LEVEL_FRAME:
            o = self.g.run(1, START if t % 8 < 3 else 0, 0, pads); t += 1
            if t > 6000: sys.exit("no level after 6000 logic frames")
        while not o.inlevel:
            o = self.g.run(1, 0, 0, pads); t += 1
            if t > 9000: sys.exit("the level does not get bright")
        return Node(None, pads), o

    def take(self):
        if not self.free: self.evict()
        return self.free.pop()

    def add(self, node, o, kept=None):
        """a place that was reached: a new cell, or a better machine for a known one. kept: the slot that holds the machine already"""
        ways = self.passages(o.room)
        key = self.key(o) + ((o.zone,) if ways else ())
        old = self.cells.get(key)
        if old and (old.obs.two, -old.obs.logic) >= (o.two, -o.logic): return None
        if kept is None:
            slot = old.slot if old and old.slot is not None else self.take()
            self.g.save(slot)
        else:
            slot = kept
            if old and old.slot is not None: self.g.drop_many([old.slot]); self.free.append(old.slot)
        c = Cell(key, node, slot, o, self.born); self.born += 1
        if old: c.tries, c.born = old.tries // 2, old.born
        else: self.order.append(c)
        self.cells[key] = c
        if old and old in self.order: self.order[self.order.index(old)] = c
        return c

    def key(self, o):
        """the cell of a place. In a boss's room the place says little and the time much (he can be hurt only now and then): hits, time in steps of 128
        frames, place in steps of 64. In a level that has not got on for `--stale` seconds the time joins the place (64 frames, a round of 512), so that
        waiting for a platform or a rope is a way of its own."""
        if self.level in BOSS or self.level == 227: return (o.room, o.x >> 6, o.y >> 6, o.hits, o.logic >> 7)
        if o.state == IN_BARREL: return o.cell() + ("barrel", (o.logic >> 3) & 63)      # in a barrel that shoots, when B is pressed is everything: each 8 frames a place
        more = ()
        if o.bounces and o.state in AIR: more += ("bounce", o.bounces)
        if self.a.state and self.a.near:             # the thing to get to moves (a barrel that is carried, thrown, rolls): where it is belongs to the place
            more += tuple((o.w(0xB19 + k) >> 5, o.w(0x1029 + k)) for k in range(6, 0xA8, 2) if o.w(0xD45 + k) == self.a.near)[:2] + (o.carries,)
        if self.fuelled: more += (o.fuel >> 12,)
        if self.lamps: more += (o.lamp != 0,)
        if self.phase and not (self.wander and self.water): return o.cell() + more + ((o.logic >> 6) & 7,)
        return o.cell() + more

    def evict(self):                 # the machine of the cell that was tried most among the older ones is forgotten; the cell stays known
        live = [c for c in self.order[:-40] if c.slot is not None and c is not self.busy] or [c for c in self.order if c.slot is not None and c is not self.busy]
        c = max(live, key=lambda c: (c.tries, -c.born))
        self.g.drop(c.slot); self.free.append(c.slot); c.slot = None

    def passages(self, room):
        """under water the picture stays in a zone of the camera until the Kong has got through a passage into the next one (docs/ground.md "Camera zones";
        type $5D): the straight line to the end leads into dead ends there. Not empty = such a level: then the number of zones a way has led through
        counts before the distance (the zone is $1E0F)."""
        if room not in self.ways:
            mine = room == self.level or playmap.ROM[0x3CBACA + room] == self.level
            ex = playmap.exits(room) if mine else []
            self.ways[room] = [(x, y, f.get(0x1375, x), f.get(0x13E9, y)) for kind, x, y, word, f in playmap.entries(room) if f.get(0x0D45) == 0x5D] if any(e[2] == 0x6B for e in ex) and not any(e[2] in (0x6A, 0x12) for e in ex) else []
        return self.ways[room]

    def water_way(self, g):
        """for each zone of the camera: how many zones it is from the one that shows the end, and the link to take (side, condition, neighbour, mask).
        The picture's y counts downwards from $7000 (seen: the camera's goal $1A50 + the Kong's y = $6F88 where no edge holds it)."""
        zs = playzones.zones()
        gx, gy = g[0], 0x7000 - g[1]
        hops = {i: 0 for i, (x, w, y, h, _) in enumerate(zs) if x <= gx <= x + w + 0x100 and y <= gy <= y + h + 0xE0}
        step, todo = {}, list(hops)
        while todo:
            b = todo.pop(0)
            for a, z in enumerate(zs):
                for link in z[4]:
                    if link[2] == b and a not in hops: hops[a] = hops[b] + 1; step[a] = link; todo.append(a)
        return zs, hops, step

    def water_far(self, o, g):
        """under water: the zones still to go through count first; inside a zone, the way to the neighbour that leads on: the place where the picture's corner
        would lie in the neighbour's rectangle, or, if the link opens only while the Kong is in a passage (type $5D) and he is not, that rectangle"""
        if self.water is None: self.water = self.water_way(g)
        zs, hops, step = self.water
        z = o.zone >> 1
        if z not in hops: return 100000 * 150 + abs(o.x - g[0]) + abs(o.y - g[1])
        if hops[z] == 0: return max(0, g[0] - o.x)                  # the end is passed when x is beyond its x (c/enemies2_ways.c)
        side, cond, to, mask = step[z]
        if cond == 1 and not o.passage:
            d = min(max(min(x0, x1) - o.x, 0, o.x - max(x0, x1)) + max(min(y0, y1) - o.y, 0, o.y - max(y0, y1)) for x0, y0, x1, y1 in self.passages(o.room))
            return 100000 * hops[z] + 2000 + d
        nx, nw, ny, nh, _ = zs[to]
        cx, cy = o.x - 0x80, 0x7000 - o.y - 0x78                    # where the picture's corner wants to be
        d = max(nx - cx, 0, cx - (nx + nw)) + max(ny - cy, 0, cy - (ny + nh))
        if cond == 1: d = (max(cx - (nx + nw), 0) if side == 0 else max(nx - cx, 0) if side == 1 else max(cy - (ny + nh), 0) if side == 2 else max(ny - cy, 0))
        return 100000 * hops[z] + d

    def water_aim(self, o):
        """under water with zones: the buttons that lead towards the next zone (or the passage, or the end), or 0"""
        if self.level in BOSS or self.level == 227 or self.far(o) is None or not self.passages(o.room): return 0
        g = self.goals[o.room]
        if self.water is None: self.water = self.water_way(g)
        zs, hops, step = self.water
        z = o.zone >> 1
        if z not in hops: return 0
        if hops[z] == 0: tx, ty = g[0] + 8, g[1]
        else:
            side, cond, to, mask = step[z]
            if cond == 1 and not o.passage:
                x0, y0, x1, y1 = min(self.passages(o.room), key=lambda q: abs((q[0] + q[2]) // 2 - o.x) + abs((q[1] + q[3]) // 2 - o.y))
                tx, ty = (x0 + x1) // 2, (y0 + y1) // 2
            else:
                nx, nw, ny, nh, _ = zs[to]
                tx = min(max(o.x - 0x80, nx), nx + nw) + 0x80
                ty = 0x7000 - 0x78 - min(max(0x7000 - o.y - 0x78, ny), ny + nh)
        return (RIGHT if tx > o.x + 8 else LEFT if tx < o.x - 8 else 0) | (UP if ty > o.y + 8 else DOWN if ty < o.y - 8 else 0)

    def far(self, o, wp=frozenset()):
        """how far it still is to the level's end: pixels, sideways plus up or down, to the thing of type $6A in the list of this room (tools/playmap.py);
        None when the room has none (bonus rooms)"""
        if getattr(o, "doomed", False): return None
        if self.level == 104:
            # the king (slot $0C; c/enemies2_king.c): his stage $1539 is 3 or 4 while the crown is off and he can be hit, and he waits in 4 until he is: then the
            # places near him count (x $0B25). Otherwise his list goes on by itself, and the later place is the nearer one.
            base = 1000 * (30 - o.hits)
            if o.w(0x1539) in (3, 4): return base - 800 + min(400, abs(o.x - o.w(0x0B25)))
            return base - min(390, o.logic >> 8)
        if self.level in BOSS or self.level == 227: return 1000 * (30 - o.hits) - (o.logic >> 7)
        if self.a.state and self.a.near:
            # a barrel (docs/things.md): state 2 flies or rolls, 1 and 6 held, 0 lies. State $19 of the Kong wants a landing on a steel one from above ($BFD053)
            live = [(o.w(0xB19 + k), o.w(0xBC1 + k), o.w(0x1029 + k)) for k in range(6, 0xA8, 2) if o.w(0xD45 + k) == self.a.near]
            if live: return min(abs(o.x - x) + abs(o.y - y) + (0 if st == 2 else 1000 if st in (1, 6) else 2000) for x, y, st in live)
        if self.a.state and self.a.near and o.room not in self.goals:
            at = [(x, y) for kind, x, y, word, f in playmap.entries(o.room) if f.get(0x0D45) == self.a.near]
            self.goals[o.room] = at[0] if at else None; self.steep[o.room] = 1
        if o.room not in self.goals:
            parent = playmap.ROM[0x3CBACA + o.room]             # $BCBACA + n: the level a start belongs to (docs/levels.md)
            g = [] if o.room != self.level and parent != self.level else ([e for e in playmap.exits(o.room) if e[2] in (0x6A, 0x12)] or [e for e in playmap.exits(o.room) if e[2] == 0x6B])
            self.goals[o.room] = g[-1][:2] if g else None
            # a room that is higher than wide between its first place and its end (level 109): up counts four times, or a shaft on the far side never looks nearer
            self.steep[o.room] = 4 if g and abs(o.y - g[-1][1]) > abs(o.x - g[-1][0]) else 1
        g = self.goals[o.room]
        if g is None: return None
        ways = self.passages(o.room)
        if ways: return self.water_far(o, g)
        return abs(o.x - g[0]) + self.steep.get(o.room, 1) * abs(o.y - g[1]) - (o.fuel >> 7 if self.fuelled else 0)       # a full tank ($A000) counts like 320 pixels

    def pick(self):
        """the place to go on from: mostly one of those nearest to the level's end, sometimes one of the newest, sometimes any; the more often tried, the less"""
        live = [c for c in self.order if c.slot is not None]
        r = self.rng.random()
        if self.wander and self.water:              # stuck inside a zone of the camera: its rectangle says where the picture may go, not where the water is. Any place of the zones nearest to the end
            best = min(self.far(c.obs) for c in live if self.far(c.obs) is not None) // 100000
            zone = [c for c in live if self.far(c.obs) is not None and self.far(c.obs) // 100000 <= best + 1]
            return self.rng.choices(zone, [1 / (1 + c.tries) ** 2 for c in zone])[0]
        if self.wander: r *= 0.45                  # under water the straight line to the end says little: mostly any place, or a new one
        if r < 0.12: return self.rng.choices(live, [1 / (1 + c.tries) for c in live])[0]
        near = sorted((c for c in live if self.far(c.obs) is not None), key=lambda c: self.far(c.obs, c.node.wp))[:60]
        if r < 0.3 or not near: near = live[:-61:-1]
        return self.rng.choices(near, [0.9 ** i / (1 + c.tries) ** 2 for i, c in enumerate(near)])[0]

    def macro(self, o):
        """a few frames of buttons that fit what the Kong is doing: [(pad, frames)]"""
        r = self.rng
        if o.state in WATER:
            d = r.choices([RIGHT, RIGHT | UP, RIGHT | DOWN, UP, DOWN, LEFT, LEFT | UP, LEFT | DOWN, 0], [30, 12, 12, 10, 10, 6, 3, 3, 4])[0]
            n = r.randint(4, 24)
            aim = self.water_aim(o)
            if aim and r.random() < 0.5:           # towards the next zone of the camera: both directions, or one of them alone (sinking along the bottom needs no stroke)
                d = r.choice([aim, aim, aim & (RIGHT | LEFT), aim & (UP | DOWN)]); n = r.randint(8, 60)
            if o.state == 0x30: return [(d | (Y if r.random() < 0.15 else 0), n)]
            if r.random() < 0.3:                   # several strokes in a row: the only way up a shaft (one stroke and a pause sinks back)
                gap = r.randint(3, 9)
                return [x for _ in range(r.randint(3, 7)) for x in ((d | B, 2), (d, gap))]
            return [(d | B, 2), (d, n)] if r.random() < 0.7 else [(d, n)]
        if o.state in ROPE:
            d = r.choices([UP, DOWN, RIGHT, LEFT, 0], [30, 20, 25, 15, 10])[0]
            if d in (RIGHT, LEFT) and r.random() < 0.8: return [(d | Y, 1), (d | Y | B, r.randint(4, 24))]
            return [(d | (Y if r.random() < 0.5 else 0), r.randint(4, 30))]
        if o.state == IN_BARREL:
            if r.random() < 0.5: return [(0, r.randint(2, 20))]
            d = r.choice([0, 0, RIGHT, LEFT])
            return [(d, r.randint(1, 8)), (d | B, 2), (d, r.randint(8, 30))]
        d = r.choices([RIGHT, LEFT, 0, DOWN, UP], [72, 10, 10, 4, 4])[0]
        pad = d | (Y if r.random() < 0.8 else 0)
        n = r.randint(3, 26)
        kind = r.random()
        if kind < 0.45: return [(pad, 1), (pad | B, n)]                # a jump: B pressed anew, held
        if kind < 0.52: return [(pad & ~Y, 2), (pad | Y, n)]           # Y pressed anew: a roll, or takes a barrel
        if kind < 0.56: return [(pad | B, n)]                          # B stays held
        return [(pad, n)]

    def settle(self, o, pads):       # a change of screens: nothing held until the game is in a level or on the map again
        t = 0
        while not o.inlevel and not (o.screen == MAP_FRAME and o.bright == 0x0F) and o.screen != CRANKY_FRAME and t < 6000:
            o = self.g.run(20, 0, 0, pads); t += 20
        return o

    def expand(self):
        """from a place that was reached: buttons, as long as they lead to new places; None, or (way, what the game shows) when the level is finished"""
        c = self.pick(); c.tries += 1; self.expansions += 1
        self.busy = c                # its machine must not be forgotten while it is gone on from
        o, node, pads, load, dry, patience, rounds = c.obs, c.node, [], c.slot, 0, self.rng.randint(2, 6), 0
        if self.level in BOSS or self.level == 227: patience = self.rng.randint(6, 16)     # in a boss's room a new place is rare and time is what counts
        while dry < patience and rounds < 60:               # 60: in a barrel that moves every moment is a new place; one round must not go on for ever
            steps, slots = [], []
            for _ in range(4):
                m = self.macro(o)
                for i, (pad, n) in enumerate(m):
                    steps.append((n, pad, 0, self.take() if i == len(m) - 1 else -1))
            slots = [st[3] for st in steps if st[3] >= 0]
            mark = len(pads)
            try: got, stopped = self.g.batch(load, c.obs, steps, pads)
            except Hang:
                # a finding, not a bad end: these buttons lead to a logic frame that never ends. The way there is kept to be played again.
                f = os.path.join(OUT, "hang%d.rec" % self.level)
                write_rec(f, self.a.level, node.way() + pads + [(st[1], st[2], st[0]) for st in steps[len(pads) - mark:]], 60, "")
                print("NO ANSWER for 300 s: the way is in %s (the last %d entries are the steps that were being played)" % (os.path.relpath(f, ROOT), len(steps)), flush=True)
                self.g.p.kill(); sys.exit(3)
            load, over, cut = -1, [], 0
            if self.a.nowarp and any(self.warped(o if i == 0 else got[i - 1][0], g[0]) for i, g in enumerate(got)):
                self.g.drop_many(slots); self.free += slots; self.deaths += 1; return None
            for o, slot, idx in got:
                if slot < 0: continue
                slots.remove(slot)
                new = self.add(Node(node, pads[cut:idx]), o, slot) if o.inlevel and o.firm else None
                if new: node, dry, cut = new.node, 0, idx; c.found += 1
                else: over.append(slot); dry += 1
            del pads[:cut]
            self.g.drop_many(over); self.free += over + slots
            o = got[-1][0]
            rounds += 1
            if (o.w(0x1E2B) or o.w(0x579) & 0x2000) and rounds < 60: dry = 0       # LevelEnd, or GameFlags "a boss is beaten": the game is on its way out by itself
            if stopped:
                if o.dead or o.lives < c.obs.lives or (o.two < c.obs.two and not self.a.lose): self.deaths += 1; return None
                o = self.settle(o, pads)
                if o.lives < c.obs.lives or o.dead: self.deaths += 1; return None
                if self.a.nowarp and self.warped(c.obs, o): self.deaths += 1; return None
                if self.won(o): return Node(node, pads), o
                if o.screen == MAP_FRAME: self.deaths += 1; return None      # out of the level without having finished it
                if not o.inlevel: self.deaths += 1; return None
                if o.firm:
                    new = self.add(Node(node, pads), o)
                    if new: node, pads, dry = new.node, [], 0
        return None

    def follow(self, way, node, o):
        """a way that was written down before, played again: the places along it are the ones to go on from. (way, what the game shows) if it finishes the level"""
        pads = []
        for p1, p2, n in way:
            while n > 0:
                before = o.logic
                o = self.g.run(min(n, 8), p1, p2, pads)
                n -= o.logic - before
                if o.dead or o.lives < self.lives: return None
                if o.inlevel and o.firm and o.state not in LEAVING:
                    new = self.add(Node(node, pads), o)
                    if new: node, pads = new.node, []
        o = self.settle(o, pads)
        if self.won(o): return Node(node, pads), o
        return None

    def warped(self, was, o):
        """from one part of the level itself to another one far away, through a dark picture: a hidden short cut (level 47 has one near its start, which the
        search found by itself). --nowarp throws such a round away, so that the recording walks the level."""
        mine = lambda r: r == self.level or playmap.ROM[0x3CBACA + r] == self.level
        return o.screen == LEVEL_FRAME and mine(was.room) and mine(o.room) and abs(o.x - was.x) > 0x800      # on the map $3E is a place, not a room

    def won(self, o):
        """on the map again, and the level counts as finished: its mark ($0583 + level, bit 0); after a boss (224-229) the island's map with the cursor on a world"""
        if self.a.state: return o.inlevel and o.state == self.a.state           # --state: the play ends when the Kong is in this state
        if self.level == 104: return o.screen == CRANKY_FRAME
        if o.screen != MAP_FRAME or o.lives < self.lives: return False
        return 0xE6 <= o.room <= 0xED if self.level >= 224 else bool(o.mark(self.level) & 1)

    def clear(self):
        self.g.drop_many([c.slot for c in self.order if c.slot is not None])
        self.cells, self.order, self.free, self.born, self.goals, self.ways = {}, [], list(range(self.a.slots - 1, 0, -1)), 0, {}, {}; self.water = None

    def solve(self, root, o, level, seconds, guide=None):
        """from the machine as it is, in a level: (way, what the game shows) when it is finished and the map is there; None when the time is up (then
        self.nearest() is the place that got furthest)"""
        self.level, self.lives = level, o.lives
        self.home, self.banned = o.room, set()
        kinds = {f.get(0x0D45) for kind, x, y, word, f in playmap.entries(level)} if level not in BOSS and level != 227 else set()
        self.fuelled, self.lamps = 0x5C in kinds, 0x68 in kinds
        Obs.drum = level == 227
        self.phase, self.best, self.best_at = False, None, time.time()
        if level in BOSS: self.g.say("C %X %X" % BOSS[level])
        self.add(root, o)
        start, shown = time.time(), time.time()
        if guide:
            done = self.follow(guide, root, o)
            print("followed a way of %d frames: %s" % (sum(w[2] for w in guide), "it finishes the level" if done else "%d cells, on from there" % len(self.cells)), flush=True)
            if done: return done
        while time.time() - start < seconds:
            done = self.expand()
            if done: return done
            if level not in BOSS and level != 227:
                d = self.far(self.nearest().obs, self.nearest().node.wp)
                if d is not None and (self.best is None or d < self.best - 16):
                    self.best, self.best_at = d, time.time()
                    self.wander = False
                    if self.phase: self.phase = False; print("on again (%d pixels): places count without the time" % d, flush=True)
                elif not self.phase and time.time() - self.best_at > self.a.stale and self.doomed():
                    self.best, self.best_at = None, time.time()
                elif not self.phase and time.time() - self.best_at > self.a.stale:
                    self.wander = True          # the straight line to the end says little here (water; a climb that first leads away, level 109): mostly any place, or a new one
                    self.phase = True; self.best_at = time.time(); print("no way on for %d s at %s pixels: the time counts with the place" % (self.a.stale, self.best), flush=True)
            if time.time() - shown > 30:
                shown = time.time()
                print("%4.0f s: %d cells, %d expansions, %d ended badly, %d frames tried; nearest to the end: %s" % (
                    shown - start, len(self.cells), self.expansions, self.deaths, self.g.frames, self.nearest().obs), flush=True)
        return None

    def run(self):
        """one level, entered as LEVEL= does it"""
        a = self.a
        root, o = self.prelude()
        print("in the level: %s" % o, flush=True)
        name = a.name or "level%d" % a.level
        part = os.path.join(OUT, name + ".part.rec")
        guide = cut(read_way(part), o.logic - 1) if os.path.exists(part) and not a.fresh else None
        done = self.solve(root, o, a.level, a.seconds, guide)
        if done:
            node, end = done
            want = "until :map 600; want %04X/01=01; say level %d finished" % (0x583 + a.level, a.level)
            if a.state: want = "until %04X=%04X 30; say state %02X in level %d" % (0x1029 + end.k, a.state, a.state, a.level)
            if a.level == 104: want = "until :cranky 3000; say the last fight is won"
            if a.level >= 224: want = "until :map 600; want 003E>00E5&003E<00EE; say the boss of level %d is beaten" % a.level
            write_rec(os.path.join(OUT, name + ".rec"), a.level, node.way(), 300, want)
            open(os.path.join(OUT, name + ".root"), "w").write("%d\n" % o.logic)
            if os.path.exists(part): os.unlink(part)
            print("level %d FINISHED: %s | %d logic frames, %d expansions, %d ended badly, %d cells, %d frames tried -> build/play/%s.rec" % (
                a.level, end, end.logic, self.expansions, self.deaths, len(self.cells), self.g.frames, name), flush=True)
            self.g.close(); return 0
        far = self.nearest()
        write_rec(part, a.level, far.node.way(), 60, "")
        self.chart(os.path.join(ROOT, "build/scratch/play", "cells%d.txt" % a.level), far)
        print("level %d NOT FINISHED after %d seconds, %d cells, %d expansions, %d ended badly; nearest to the end (%s pixels): %s" % (
            a.level, a.seconds, len(self.cells), self.expansions, self.deaths, self.far(far.obs, far.node.wp), far.obs), flush=True)
        self.g.close(); return 1

    def game(self):
        """the game from power-on, as it is: through the menus to the map, then level after level as the map offers them (A on the place where the cursor
        stands; a finished level moves it on). build/play/<name>.rec grows with each finished level; a later call plays it again and goes on."""
        a, g = self.a, self.g
        name = a.name or "game"
        path = os.path.join(OUT, name + ".rec")
        o, t = g.first, 0
        pads, start, levels = [(0, 0, o.logic - 1)], time.time(), []
        if os.path.exists(path) and not a.fresh:
            for p1, p2, n in cut(read_way(path), o.logic - 1):
                while n > 0:
                    before = o.logic
                    o = g.run(n, p1, p2, pads); n -= o.logic - before
            levels = [i for i in range(0xE6) if o.mark(i) & 1]
            print("played %s again: %s; finished: %s" % (os.path.relpath(path, ROOT), o, " ".join(map(str, levels))), flush=True)
        if a.two and not levels:
            # two players: Start until the choice of a file ($F848), Start, then on the choice of players ($E047) Up for the team ($42 = 1) or Down for the
            # contest ($42 = 2), Start (as the scenarios `team` and `contest` of cfg/scenarios.json do it with steps). Pad 2 is plugged in and not touched.
            team = a.two in ("team", "takeover")
            def until(what, limit, pad=0):
                nonlocal o, t
                n = 0
                while not what(o):
                    o = g.run(1, pad if n % 8 < 3 else 0, 0, pads); n += 1
                    if n > limit: sys.exit("two players: stuck on screen %04X after %d logic frames" % (o.screen, o.logic))
            until(lambda o: o.screen == 0xF848 and o.bright == 0x0F, 6000, START)
            o = g.run(70, 0, 0, pads); o = g.run(3, START, 0, pads)
            until(lambda o: o.screen == 0xE047 and o.bright == 0x0F, 3000)
            o = g.run(20, 0, 0, pads); o = g.run(3, UP if team else DOWN, 0, pads); o = g.run(20, 0, 0, pads)
            if o.w(0x116D) != (1 if team else 2): sys.exit("two players: the line of the choice is %d" % o.w(0x116D))
            o = g.run(3, START, 0, pads)
            until(lambda o: o.screen == MAP_FRAME and o.bright == 0x0F, 3000)
            if o.w(0x42) != (1 if team else 2): sys.exit("two players: $42 is %d on the map" % o.w(0x42))
            print("two players (%s): on the map at logic frame %d, $42 = %d, turn $44 = %d" % (a.two, o.logic, o.w(0x42), o.w(0x44)), flush=True)
        while not (o.screen == MAP_FRAME and o.bright == 0x0F):
            o = g.run(1, START if t % 8 < 3 else 0, 0, pads); t += 1
            if t > 6000: sys.exit("no map after 6000 logic frames")
        if a.two == "turn" and not levels:
            # the contest: the first player goes into the level the map offers and loses a life there (right, with jumps now and then); on the map the turn
            # is the second player's ($44 = 1), and from there the search plays with pad 2
            lives, n = o.lives, 0
            while o.w(0x44) == 0 and n < 400:
                if o.screen == MAP_FRAME and o.bright == 0x0F: o = g.run(3, A, 0, pads); o = g.run(27, 0, 0, pads)
                elif o.inlevel: o = g.run(self.rng.randint(5, 40), RIGHT | Y | (B if self.rng.random() < 0.3 else 0), 0, pads)
                else: o = g.run(20, 0, 0, pads)
                n += 1
            o = self.settle(o, pads)
            if o.w(0x44) != 1 or o.screen != MAP_FRAME: sys.exit("contest: the turn did not change: $44 = %d, screen %04X, %s" % (o.w(0x44), o.screen, o))
            print("contest: the first player lost a life (lives $0575 = %d); the turn is the second player's ($44 = %d): %s" % (o.lives, o.w(0x44), o), flush=True)
            g.swap = True
        node = Node(None, pads)
        seen, edges, moves = {}, {}, 0
        while time.time() - start < a.seconds:
            pads = []
            o = g.run(60, 0, 0, pads)                           # the cursor comes to rest
            place, t = o.room, 0
            # where to: A on a level that is not finished, or on a world of the island's map; from a house (places $EE-$FF: A leads into it) or a finished level the
            # cursor is moved, first in directions not tried from here, then to the place it has been on least. $7EF9FC + place: the level a place loads (docs/parity.md)
            here = o.m[0x1F9FC + place] if place < 0xE6 else 0
            if a.funky and 0xF4 <= place <= 0xF9:
                # Funky's house: A leads to his screen ($1C = $F592), B there into his barrel ($057D = 2) and to the island's map; there another world is
                # chosen with the pad and A leads to its map (docs/screens.md)
                pads, t = [], 0
                while o.screen == MAP_FRAME and t < 900: o = g.run(3, A, 0, pads); o = g.run(27, 0, 0, pads); t += 30
                print("A on place %02X: screen %04X" % (place, o.screen), flush=True)
                while not (o.screen == MAP_FRAME and 0xE6 <= o.room <= 0xED and o.bright == 0x0F) and t < 9000: o = g.run(3, B, 0, pads); o = g.run(27, 0, 0, pads); t += 30
                if o.screen != MAP_FRAME: print("Funky: no island after B: screen %04X" % o.screen); break
                o = g.run(60, 0, 0, pads)
                island = o.room
                print("Funky's barrel: on the island at place %02X, $057D = %04X" % (island, o.w(0x57D)), flush=True)
                for d in (LEFT, DOWN, UP, RIGHT) * 3:
                    o = g.run(3, d, 0, pads); o = g.run(60, 0, 0, pads)
                    if o.room != island: break
                other, t = o.room, 0
                while o.screen == MAP_FRAME and o.room == other and t < 900: o = g.run(3, A, 0, pads); o = g.run(27, 0, 0, pads); t += 30
                o = self.settle(o, pads); o = g.run(120, 0, 0, pads)
                print("flown from world place %02X to %02X; A there: place %02X, $057D = %04X, %s" % (island, other, o.room, o.w(0x57D), o), flush=True)
                node = Node(node, pads)
                write_rec(path, -1, node.way(), 300, "until :map 600; say Funky's flight from world %02X to %02X" % (island, other), 1)
                break
            if a.funky or place >= 0xEE or (place < 0xE6 and (o.mark(here) & 1 or here in levels or o.mark(place) & 1 or place in levels)):      # a place's number is its level's (seen: $16, $BF)
                if not seen.get(place): o = g.run(240, 0, 0, pads)       # after a level the map takes no direction for a while (seen after level 49: 60 frames were too few)
                seen[place] = seen.get(place, 0) + 1
                dirs = sorted((RIGHT, UP, DOWN, LEFT), key=lambda d: (edges.get((place, d), -1) == place, seen.get(edges.get((place, d), -1), 0)))
                if a.funky: print("map: place %02X, known ways %s" % (place, " ".join("%s>%02X" % ({RIGHT: "R", UP: "U", DOWN: "D", LEFT: "L"}[d], edges[(place, d)]) for d in (RIGHT, UP, DOWN, LEFT) if (place, d) in edges)), flush=True)
                moved = False
                for d in dirs:
                    o = g.run(3, d, 0, pads); o = g.run(110, 0, 0, pads)        # 110: a way that leads to the neighbouring map takes that long
                    o = self.settle(o, pads)
                    edges[(place, d)] = o.room
                    if o.screen != MAP_FRAME: break
                    if o.room != place: moved = True; break
                moves += 1
                if o.screen != MAP_FRAME: print("a direction on place %02X of the map leads to screen %04X: stopped" % (place, o.screen)); break
                if not moved or moves > 200: print("the cursor does not get away from place %02X of the map (%d moves): stopped" % (place, moves)); break
                node = Node(node, pads); continue
            while o.screen == MAP_FRAME and o.room == place and t < 900:          # A, until the place changes (the island's map leads to a world's) or a level is loaded
                o = g.run(3, A, 0, pads); o = g.run(27, 0, 0, pads); t += 30
            o = self.settle(o, pads)
            if o.screen == MAP_FRAME and o.room != place: node = Node(node, pads); continue
            if not o.inlevel: print("A on place %02X of the map leads to screen %04X: stopped" % (place, o.screen)); break
            parent = playmap.ROM[0x3CBACA + o.room]
            level = parent if parent and o.room < 224 else o.room
            print("place %02X: level %d (room %d): %s" % (place, level, o.room, o), flush=True)
            guide = None
            for f, skip in ((os.path.join(OUT, "%s.guide%d.rec" % (name, level)), 0), (os.path.join(OUT, "level%d.rec" % level), -1)):
                if os.path.exists(f) and not guide:
                    if skip < 0: skip = int(open(f[:-4] + ".root").read()) - 1 if os.path.exists(f[:-4] + ".root") else 1346
                    guide = cut(read_way(f), skip)
            self.clear()
            root = Node(node, pads)
            before = sum(w[2] for w in root.way())
            if a.two == "takeover" and not g.swap:
                # two players as a team: the first player's Kong is hit; the other Kong comes (states $0E, $0A) and waits, blinking, for the second player
                # (state $53, $BF8EEC; $56 under water); pad 2 presses B, and from there the search plays with pad 2
                a.state, a.lose = 0x53, True
                done = self.solve(root, o, level, 600, guide)
                a.state = 0
                if not done: print("no takeover: state $53 was not reached in 600 s: %s" % self.nearest().obs, flush=True); break
                node, o = done
                print("takeover: %s" % o, flush=True)
                pads, n = [], 0
                o = g.run(40, 0, 0, pads)
                while o.state in (0x53, 0x56) and n < 60: o = g.run(3, 0, B, pads); o = g.run(5, 0, 0, pads); n += 1
                print("the second player has pressed B: %s" % o, flush=True)
                if o.state in (0x53, 0x56): break
                g.swap = True
                self.clear(); root = Node(node, pads); guide = None
            done = self.solve(root, o, level, a.seconds - (time.time() - start), guide)
            if not done:
                far = self.nearest()
                write_rec(os.path.join(OUT, "%s.guide%d.rec" % (name, level)), -1, cut(far.node.way(), before), 60, "")
                print("game: level %d NOT FINISHED, %d cells, %d expansions, %d ended badly; nearest to the end (%s pixels): %s" % (
                    level, len(self.cells), self.expansions, self.deaths, self.far(far.obs, far.node.wp), far.obs), flush=True)
                break
            node, o = done
            levels.append(level)
            marks = "&".join("%04X/01=01" % (0x583 + i) for i in levels if i < 224)
            write_rec(path, -1, node.way(), 300, "until :map 600; want %s; say finished: %s" % (marks, " ".join(map(str, levels))), 2 if a.two else 1)
            print("game: level %d FINISHED: %s | %d expansions, %d ended badly, %d frames tried; so far: %s" % (
                level, o, self.expansions, self.deaths, g.frames, " ".join(map(str, levels))), flush=True)
            if a.two: print("two players (%s): $42 = %d, turn $44 = %d after the level" % (a.two, o.w(0x42), o.w(0x44))); break
        g.close()
        return 0

    def chart(self, path, far):
        """the places that were reached, as a chart of letters for a person to look at (32 pixels a letter, y upwards as the game counts it): where a search
        that did not finish has been. # a place, @ the nearest to the end, G the end; one chart for each room"""
        out = []
        for room in sorted({c.key[0] for c in self.order}):
            pts = {(c.key[1], c.key[2]) for c in self.order if c.key[0] == room}
            g = self.goals.get(room)
            if g: pts.add((g[0] >> 5, g[1] >> 5))
            x0, x1, y0, y1 = min(p[0] for p in pts), max(p[0] for p in pts), min(p[1] for p in pts), max(p[1] for p in pts)
            out.append("room %02X: x %04X-%04X, y %04X-%04X (top to bottom)" % (room, x0 << 5, (x1 << 5) + 31, (y1 << 5) + 31, y0 << 5))
            for y in range(y1, y0 - 1, -1):
                out.append("".join("G" if g and (x, y) == (g[0] >> 5, g[1] >> 5) else "@" if (room, x, y) == far.key[:3] else "#" if (x, y) in pts else "." for x in range(x0, x1 + 1)))
        open(path, "w").write("\n".join(out) + "\n")

    def doomed(self):
        """the 20 places nearest to the end, each left alone for 60 frames: one from which the Kong falls or dies without a button is the beginning of a fall
        (walking off an edge keeps state 0 and a speed near the ground's), not a place to go on from. True if any was such a one"""
        known = sorted((c for c in self.order if c.slot is not None and c is not self.busy and self.far(c.obs) is not None), key=lambda c: self.far(c.obs, c.node.wp))[:20]
        n = 0
        for c in known:
            if c.obs.state in WATER or c.obs.state in ROPE or c.obs.state in (IN_BARREL, 0x2E) or getattr(c.obs, "tested", False): continue
            c.obs.tested = True
            o = self.g.load(c.slot, 60)
            if o.dead or o.lives < c.obs.lives or 0x60 < ((c.obs.y - o.y) & 0xFFFF) < 0x8000 and o.room == c.obs.room: c.obs.doomed = True; n += 1
        if n: print("%d of the nearest places were the beginning of a fall: not counted any more" % n, flush=True)
        return n > 0

    def nearest(self):
        known = [c for c in self.order if self.far(c.obs) is not None]
        return min(known, key=lambda c: self.far(c.obs, c.node.wp)) if known else self.order[-1]


def check(a):
    path = os.path.join(OUT, a.check + ".rec")
    out = subprocess.run(["nice", a.exe, "--parity", ROM], capture_output=True, text=True, env=dict(os.environ, REC=path), timeout=600).stdout
    end = [l for l in out.splitlines() if l.startswith("END ")]
    marks = [l.split()[1] for l in out.splitlines() if l.startswith("MARKS ")]
    level = int(open(path).readline().split()[2])
    if not end: print("%s: FAIL the program did not get to the end of the recording" % a.check); return 1
    done = [i for i in range(0xE6) if int(marks[0][2 * i:2 * i + 2], 16) & 1]
    ok = level in done if level >= 0 else True
    print("%s: %s %s | levels marked as finished: %s" % (a.check, "OK  " if ok else "FAIL", end[0], " ".join("%d" % i for i in done) or "none"))
    for l in out.splitlines():
        if l.startswith(("STATES", "TYPES")): print("  " + l)
    return 0 if ok else 1


def shot(a):
    """pictures of a recording for a person to look at: build/play/shots/<name>_<logic frame>.png; frames with commas, default: its last one"""
    import rgbpng
    name, _, frames = a.shot.partition(":")
    path = os.path.join(OUT, name + ".rec")
    n = sum(int(l.split()[2]) for l in open(path).read().splitlines()[1:] if l and not l.startswith("WANT"))
    frames = frames or str(n)
    d = os.path.join(OUT, "shots"); os.makedirs(d, exist_ok=True)
    subprocess.run(["nice", a.exe, "--parity", ROM], capture_output=True, text=True, env=dict(os.environ, REC=path, SHOT_DIR=d, SHOT_AT=frames), timeout=600)
    for f in frames.split(","):
        ppm = os.path.join(d, f + ".ppm")
        if not os.path.exists(ppm): print("no picture for frame " + f); continue
        w, h, px = rgbpng.read_ppm(open(ppm, "rb").read())
        rgbpng.write_png(os.path.join(d, "%s_%s.png" % (name, f)), w, h, px); os.unlink(ppm)
        print(os.path.join(d, "%s_%s.png" % (name, f)))
    return 0


def where(a):
    """a recording played in the search's program: where the Kong is at its end, and every 300 frames on the way"""
    for name in a.where.split(","):
        lines = open(os.path.join(OUT, name + ".rec")).read().splitlines()
        g = Game(a.exe, int(lines[0].split()[2]))
        o, t = g.first, 0
        for f in (l.split() for l in lines[1:] if l and not l.startswith("WANT")):
            n = int(f[2])
            while n > 0:
                before = o.logic
                o = g.run(min(n, 300 - o.logic % 300), int(f[0], 16), int(f[1], 16)); n -= o.logic - before
                if o.logic % 300 == 0 and o.inlevel and a.verbose: print("  %s" % o)
        print("%s ends: %s" % (name, o))
        g.close()
    return 0


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--level", default="22", help="one level, or several with commas: one after the other, those that have a recording already are left out")
    ap.add_argument("--seconds", type=float, default=50)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--name", default="")
    ap.add_argument("--slots", type=int, default=1500, help="how many machines are kept at most (about 0.3 MB each)")
    ap.add_argument("--stale", type=float, default=60, help="seconds without getting nearer to the end after which the time becomes part of a place")
    ap.add_argument("--game", action="store_true", help="the whole game from power-on, level after level as the map offers them: build/play/<name or game>.rec")
    ap.add_argument("--fresh", action="store_true", help="do not go on from build/play/<name>.part.rec")
    ap.add_argument("--two", default="", choices=["", "team", "contest", "takeover", "turn"], help="with --game: two players, chosen in the menu by buttons; ends after the first level's goal (name: team or contest)")
    ap.add_argument("--state", type=lambda v: int(v, 16), default=0, help="hex: the play ends when the Kong is in this state (name it with --name)")
    ap.add_argument("--near", type=lambda v: int(v, 16), default=0, help="with --state, hex: go towards the first thing of this type in the level's list")
    ap.add_argument("--funky", action="store_true", help="with --game: no level is entered; the cursor walks the map to Funky's house, flies to another world, and the recording ends there")
    ap.add_argument("--nowarp", action="store_true", help="a hidden short cut inside the level is not taken")
    ap.add_argument("--lose", action="store_true", help="a Kong may be lost on the way")
    ap.add_argument("--exe", default=os.path.join(ROOT, "build/play/dkc1_headless"))
    ap.add_argument("--check", default="", help="name of a recording: play it and say what it reached")
    ap.add_argument("--shot", default="", help="name[:frame,frame]: pictures of a recording at these logic frames")
    ap.add_argument("--where", default="", help="names of recordings: where the Kong is at the end of each")
    ap.add_argument("--verbose", action="store_true")
    a = ap.parse_args()
    os.makedirs(OUT, exist_ok=True)
    if a.check: sys.exit(check(a))
    if a.shot: sys.exit(shot(a))
    if a.where: sys.exit(where(a))
    if a.state and a.near: WATCH.extend([(0xB19 + 6, 0xA2), (0xBC1 + 6, 0xA2), (0xD45 + 6, 0xA2), (0x1029 + 6, 0xA2)])
    if a.game:
        a.level = -1; WATCH.append((0x1F9FC, 0x100))
        WATCH.append((0x57D, 2))
        if a.two: WATCH.extend([(0x116D, 2), (0x42, 2), (0x44, 2)]); a.name = a.name or a.two
        sys.exit(Search(a).game())
    bad = 0
    for n in a.level.split(","):
        a.level = int(n, 0)
        if not a.name and not a.fresh and os.path.exists(os.path.join(OUT, "level%d.rec" % a.level)): print("level %d: has a recording" % a.level); continue
        bad += Search(a).run()
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
