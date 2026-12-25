#!/usr/bin/env python3
"""Makes the recordings of buttons that the screens' rare branches need, with our own program (tools/drive.py): nothing but buttons in them. tools/reccheck.py plays them.

  tools/mk_recs.py [--exe build/tests/dkc1_headless] [--out build/recs] name ...      -> <out>/<name>.rec

  idle2     nothing is pressed: logos, intro, title, copyright, intro, the title over water to its end, the intro again
  start2    Start on the title over water
  choice    the choice of players: down and up three times round with two pads, then left alone until the intro comes
  second    the choice of game left alone until the intro comes, Start there
  counter   the choice of game for more than 65536 frames (some minutes)
  mapwalk   both Kongs left and right on the map after the first level (needs build/play/level1.rec, tools/play.py)
  lost      a contest in which both players lose every life
  explore_team [line], explore_after [recording]    write nothing: print where the ways on the map lead"""
import argparse, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from drive import *
EXE, OUT, ARG = "build/tests/dkc1_headless", os.path.join(ROOT, "build/recs"), None       # --exe, --out; ARG: what explore_... is given
WATCH = {"routine": (0x1C, 2), "frame": (0x28, 2), "light": (0x51A, 2), "place": (0x3E, 2), "from": (0x40, 2), "mode": (0x42, 2), "turn": (0x44, 2), "lives": (0x575, 2), "flags": (0x579, 2),
         "map": (0x57D, 2), "line": (0x116D, 2), "game": (0x581, 2), "idle": (0x56D, 2), "xs0": (0xE89, 2), "ys0": (0xEF1, 2), "xs2": (0xE8B, 2), "kind2": (0xD47, 2), "x0": (0xB19, 2), "goal0": (0xF25, 2),
         "anim0": (0x1105, 2), "fixed": (0x14F9, 2), "kong": (0x56F, 2), "state2": (0x102B, 2), "state4": (0x102D, 2), "saying": (0x1DF7, 2), "x2": (0xB1B, 2), "codes": (0x56B, 2)}
LOGO, INTRO, TITLE, COPYRIGHT, WAVING, CHOICE, PLAYERS, MAP, CRANKY, FUNKY, CANDY, OVER, LEVEL, BUSY = 0xBC9E, 0xCC69, 0xF387, 0xF29C, 0xDA98, 0xF848, 0xE047, 0xE677, 0xEE54, 0xF592, 0xF0F3, 0xDEAC, 0x80A9, 0xA98E
def show(g, what=""):
    o = g.o; print("  %-28s logic %5d routine %04X frame %04X light %04X place %02X from %02X mode %d turn %d lives %04X flags %04X map %04X line %d game %d kind2 %02X x0 %04X anim0 %02X" % (
        what, o["logic"], o["routine"], o["frame"], o["light"], o["place"], o["from"], o["mode"], o["turn"], o["lives"], o["flags"], o["map"], o["line"], o["game"], o["kind2"], o["x0"], o["anim0"]), flush=True)
def at(r): return lambda o: o["routine"] == r
def lit(g, limit=600): return g.until(lambda o: o["light"] == 0x000F, 0, limit)
def press_until(g, pads, cond, limit=4000, gap=8):
    for _ in range(limit // (gap + 2)):
        g.tap(pads, gap)
        if cond(g.o): return g.o
    raise RuntimeError("not reached with %X: routine %04X" % (pads, g.o["routine"]))
def to_choice(g):                       # Start through logos, intro, title and copyright
    press_until(g, START, at(CHOICE)); g.until(lambda o: o["light"] == 0x000F and o["frame"] >= 0x41, 0, 600); show(g, "choice of game")
def to_players(g, game=0):
    to_choice(g)
    for _ in range(game): g.tap(DOWN, 4)
    g.tap(B); g.until(at(PLAYERS), 0, 600); lit(g); show(g, "choice of players")
def to_map(g, line=0, game=0):
    to_players(g, game)
    for _ in range({0: 0, 2: 1, 1: 2}[line]): g.tap(DOWN, 4)      # down: one player, the contest (2), the team (1)
    assert g.o["line"] == line, g.o["line"]
    g.tap(B); g.until(at(MAP), 0, 900); g.until(lambda o: o["light"] == 0x000F and o["frame"] >= 0xC2, 0, 900); show(g, "map")
def stands(o): return o["xs0"] == 0 and o["ys0"] == 0 and o["xs2"] == 0 and o["light"] == 0x000F
def walk(g, pads, limit=400):           # one step on the map; False: no way there
    g.hold(pads, 3); g.hold(0, 3)
    if stands(g.o): return False
    g.until(stands, 0, limit); g.hold(0, 4); return True

def idle2():                            # nothing is pressed: logos, intro, title, copyright, intro, the title over water to its end, the intro again
    g = Drive(EXE, WATCH)
    g.until(at(WAVING), 0, 9000, step=20); show(g, "title over water"); g.until(at(INTRO), 0, 2000, step=1); show(g, "its end"); g.hold(0, 200)
    g.write(os.path.join(OUT, "idle2.rec"))
def choice():                           # the choice of players: down three times round, up three times round, then nothing for 1200 frames
    g = Drive(EXE, WATCH, pads=2); to_players(g)        # with one pad the line stays at the first ($14F9)
    lines = []
    for p in [DOWN] * 4 + [UP] * 4 + [SELECT] * 4: g.tap(p, 6); lines.append(g.o["line"])
    print("  lines:", lines)
    g.until(at(INTRO), 0, 2000); show(g, "idle: the intro"); g.hold(0, 100)
    g.write(os.path.join(OUT, "choice.rec"))
def counter():                          # the choice of game for more than 65536 frames, a button now and then
    g = Drive(EXE, WATCH); to_choice(g)
    last = 0
    while g.o["frame"] >= last: last = g.o["frame"]; g.hold(Y, 2); g.hold(0, 898); assert g.o["routine"] == CHOICE
    show(g, "the counter has wrapped"); g.hold(0, 100)
    g.write(os.path.join(OUT, "counter.rec"))
def second():                           # the choice of game left alone for 1200 frames: the intro; Start in that intro: the choice of game again
    g = Drive(EXE, WATCH); to_choice(g)
    g.until(at(INTRO), 0, 2000); show(g, "idle: the intro"); g.hold(0, 300)
    g.tap(START); g.until(at(CHOICE), 0, 600); show(g, "Start in the intro"); g.hold(0, 100)
    g.write(os.path.join(OUT, "second.rec"))
def explore_team():
    line = int(ARG or 1)
    g = Drive(EXE, WATCH, pads=2); to_map(g, line=line)
    g.until(stands, 0, 300); g.tap(B); g.until(lambda o: o["place"] == 0x16 and o["routine"] == MAP and o["light"] == 0x000F and o["frame"] >= 0xC2, 0, 900); g.until(stands, 0, 300); show(g, "world 1")
    for d, n in ((RIGHT, "right"), (LEFT, "left"), (UP, "up"), (DOWN, "down"), (RIGHT, "right"), (LEFT, "left"), (UP, "up"), (DOWN, "down")):
        ok = walk(g, d); show(g, n + (" walked" if ok else ""))
        if g.o["routine"] != MAP: break
def follow(g, path):                    # the buttons of another recording (build/play/*.rec, made by the part `play` with the same program)
    for l in open(os.path.join(ROOT, path)).read().splitlines()[1:]:
        f = l.split()
        if len(f) == 3 and f[0] != "WANT" and int(f[2]): g.hold(int(f[0], 16), int(f[2]), int(f[1], 16))
def explore_after():
    name = ARG or "level1"; head = open(os.path.join(ROOT, "build/play/%s.rec" % name)).readline().split()
    g = Drive(EXE, WATCH, pads=int(head[6]), level=int(head[2])); follow(g, "build/play/%s.rec" % name); show(g, "the recording's end")
    g.until(lambda o: o["routine"] == MAP and o["light"] == 0x000F and o["frame"] >= 0xC2, 0, 1500); g.until(stands, 0, 300); show(g, "map")
    for d, n in ((RIGHT, "right"), (LEFT, "left"), (UP, "up"), (DOWN, "down"), (RIGHT, "right"), (LEFT, "left"), (UP, "up"), (DOWN, "down")):
        ok = walk(g, d); show(g, n + (" walked" if ok else ""))
        if g.o["routine"] != MAP: break
def mapwalk():                          # after the first level, with both Kongs: left and right on the map, twice
    head = open(os.path.join(ROOT, "build/play/level1.rec")).readline().split()
    g = Drive(EXE, WATCH, pads=int(head[6]), level=int(head[2])); follow(g, "build/play/level1.rec")
    g.until(lambda o: o["routine"] == MAP and o["light"] == 0x000F and o["frame"] >= 0xC2, 0, 1500); g.until(stands, 0, 300); show(g, "map")
    for d in (LEFT, RIGHT, LEFT, RIGHT): assert walk(g, d); show(g, "walked")
    g.hold(0, 60); g.write(os.path.join(OUT, "mapwalk.rec"))
def lost():                             # a contest: both players lose every life in the first level; the game over of each
    GAMEOVER = 0xDEAC
    g = Drive(EXE, WATCH, pads=2); to_map(g, line=2); seen = 0
    for n in range(400):
        o = g.o
        if o["routine"] == GAMEOVER:
            seen += 1; show(g, "game over %d" % seen); g.hold(0, 200, 0); g.hold(START, 2, START)
            g.until(lambda o: o["routine"] != GAMEOVER, 0, 1500); show(g, "after it")
            if seen == 2: break
        elif o["routine"] == MAP: g.hold(B, 2, B); g.hold(0, 30, 0)
        elif o["routine"] == 0x80A9: g.hold(RIGHT, 30, RIGHT)
        else: g.hold(0, 30, 0)
        if n % 20 == 0: show(g, "step %d" % n)
    g.hold(0, 300, 0); show(g, "end"); g.write(os.path.join(OUT, "lost.rec"))
def start2():                           # Start on the title over water: the choice of game
    g = Drive(EXE, WATCH); g.until(at(0xDA98), 0, 6000); show(g, "title over water"); g.hold(0, 200)
    g.tap(START); g.until(at(CHOICE), 0, 600); show(g, "choice of game"); g.hold(0, 100)
    g.write(os.path.join(OUT, "start2.rec"))
RECORDINGS = [idle2, start2, choice, second, counter, mapwalk, lost]
def main():
    global EXE, OUT, ARG
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("names", nargs="+"); ap.add_argument("--exe", default=EXE); ap.add_argument("--out", default=OUT); a = ap.parse_args()
    EXE, OUT = os.path.abspath(a.exe) if os.path.exists(a.exe) else a.exe, os.path.abspath(a.out); os.makedirs(OUT, exist_ok=True)
    if a.names[0] in ("explore_team", "explore_after"): ARG = (a.names[1:] or [None])[0]; return globals()[a.names[0]]()
    known = {f.__name__: f for f in RECORDINGS}
    unknown = [n for n in a.names if n not in known]
    if unknown: sys.exit("mk_recs: no such recording: %s (there are %s)" % (" ".join(unknown), " ".join(known)))
    for n in a.names: print(n, flush=True); known[n]()
if __name__ == "__main__":
    main()
