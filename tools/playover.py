#!/usr/bin/env python3
"""A recording of buttons that loses every life and ends on the game-over screen: build/play/gameover.rec.

  tools/playover.py [--level 1] [--exe build/play/dkc1_headless]

Nothing clever: in the level the pad leans right and jumps now and then (seeded), on the map A is pressed until the level is entered again. It ends when the frame
routine is that of the game over ($DEAC, docs/parity.md), and writes what tools/play.py writes: pads by logic frames, and a WANT line for Mesen2."""
import argparse, os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import play

OVER_FRAME = 0xDEAC


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--level", type=int, default=1); ap.add_argument("--exe", default=os.path.join(play.ROOT, "build/play/dkc1_headless"))
    ap.add_argument("--seed", type=int, default=1); ap.add_argument("--name", default="gameover")
    a = ap.parse_args()
    rng = random.Random(a.seed)
    g = play.Game(a.exe, a.level)
    o, t = g.first, 0
    pads = [(0, 0, o.logic - 1)]
    while o.screen != play.LEVEL_FRAME:                       # the way in, as tools/play.py
        o = g.run(1, play.START if t % 8 < 3 else 0, 0, pads); t += 1
        if t > 6000: sys.exit("no level after 6000 logic frames")
    lives, seen = o.lives, []
    while o.screen != OVER_FRAME and o.logic < 60000:
        if o.screen == play.MAP_FRAME and o.bright == 0x0F:
            o = g.run(3, play.A, 0, pads); o = g.run(27, 0, 0, pads)
        elif o.inlevel:
            pad = play.RIGHT | play.Y | (play.B if rng.random() < 0.3 else 0)
            o = g.run(rng.randint(4, 20), pad, 0, pads)
        else: o = g.run(10, 0, 0, pads)
        if o.lives != lives and o.lives < 0x8000: seen.append((o.logic, o.lives)); lives = o.lives
    if o.screen != OVER_FRAME: sys.exit("no game over after %d logic frames; lives: %s" % (o.logic, seen))
    o = g.run(120, 0, 0, pads)
    play.write_rec(os.path.join(play.OUT, a.name + ".rec"), a.level, pads, 120, "until 001C=DEAC 600; say game over")
    print("game over at logic frame %d; lives went: %s -> build/play/%s.rec" % (o.logic, " ".join("%d:%d" % s for s in seen), a.name))
    g.close()


if __name__ == "__main__":
    main()
