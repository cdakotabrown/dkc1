#!/usr/bin/env python3
"""A song in the sound CPU's memory while a recording of buttons is played, against the ROM. docs/sound.md, "Song $1A"

  tools/spcmem.py --exe build/tests/dkc1_headless [--rec level1] [--song 1A] [--every 60]

Song $1A (the tune of a level finished for the first time) is asked for only when a level is left for the map for the first time; the rooms and screens that
tools/check_assets.py sound looks at never get there, the recordings of tools/play.py do. The program plays build/play/<rec>.rec (REC=) and prints the sound
memory every so many video frames (APU_DUMP=a,b,...). In the last of these in which the sound chip runs and the song's block lies at its address, compared
with the ROM: the song's block, the effects, every sample of the common list and of the song's list where the directory says (check_assets.sound_compare).
That the same memory is what Mesen2 has: tools/pclockstep.py --scenario play:<rec> --apu 60.
Exit code 1 if the song is never found or a byte differs."""
import argparse, os, subprocess, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game, check_assets, data_sound


def dumps(exe, rec, frames):
    """{video frame: 64 KiB of memory and the chip's 128 registers}"""
    clean = {k: v for k, v in os.environ.items() if k not in ("FRAMES", "LEVEL", "SEED", "RIGHT", "NATIVE", "HASH_EVERY", "DUMP_AT", "PEEK", "APU_LOG")}
    env = dict(clean, REC=rec, APU_DUMP=",".join(map(str, frames)), SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy")
    p = subprocess.run(["nice", exe, "--parity", os.path.join(game.DIR, game.ROM)], capture_output=True, text=True, timeout=900, env=env)
    got = [bytes.fromhex(l.split()[1]) for l in p.stdout.splitlines() if l.startswith("APUDUMP ")]
    return dict(zip(frames, got)), p.stdout, p.stderr          # in rising order, as asked for: the program prints them so


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--exe", required=True)
    ap.add_argument("--rec", default="level1")
    ap.add_argument("--song", default="1A")
    ap.add_argument("--every", type=int, default=60)
    a = ap.parse_args()
    song = int(a.song, 16)
    rec = os.path.join(game.ROOT, "build/play", a.rec + ".rec")
    if not os.path.exists(rec): sys.exit("no %s (tools/play.py makes the recordings)" % os.path.relpath(rec, game.ROOT))
    found, start, seen = None, a.every, 0
    while True:                                 # 64 dumps a run: as many runs as the play is long
        frames = list(range(start, start + 64 * a.every, a.every))
        got, out, err = dumps(a.exe, rec, frames)
        if not got and not seen: sys.exit("the program printed no sound memory\n" + err[-600:])
        seen += len(got)
        for f in sorted(got):
            if not got[f][0x10000 + 0x6C] & 0x80 and check_assets.song_in_memory(got[f], song): found = (f, got[f])
        if len(got) < len(frames): break
        start = frames[-1] + a.every
    if found is None:
        print("song $%02X: in none of %d looks into the sound memory of %s did its block lie at its address while the chip ran" % (song, seen, a.rec))
        return 1
    f, ram = found
    total, bad = check_assets.sound_compare(ram, song, "%s, video frame %d" % (a.rec, f), any_list=True)
    print("song $%02X in the sound memory (recording %s, video frame %d, %d looks): %d bytes of the song, the effects and the samples compared, %d differ" % (song, a.rec, f, seen, total, bad))
    return 0 if total and not bad else 1


if __name__ == "__main__":
    sys.exit(main())
