#!/usr/bin/env python3
"""The sound CPU of the PC program against Mesen2's, byte by byte. Reports, repairs nothing. docs/sound.md, "Against Mesen2"

  tools/spcdiff.py --exe build/pc/dkc1_headless [--scenario attract] [--seed 1] [--frames 1200] [--every 1] [--dumps 6]

First the fingerprints of memory, registers and echo buffer every so many video frames (tools/pclockstep.py --apu makes the same ones and fails on a difference),
then for the first few frames in which memory outside of the echo buffer or registers (all 128, ENVX and OUTX too) differ all bytes of both sides. Both sides are
looked at when line 225 begins (tools/lua/apu_log.lua). Names: cfg/spc.d/. Exit code 1 if anything differs."""
import argparse, sys, pathlib

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import pclockstep, spcdis

SKIP = [(0xF0, 0xFF)]                   # the ports and timers: as memory they mean nothing


def replay(log, path):
    """what the program is given, as compare() in tools/pclockstep.py writes it; without a second pad, battery memory and pokes: only for scenarios without them"""
    lines = log.splitlines()
    rows = ["LOGIC %d" % sum(l.startswith("LS ") for l in lines), "LEVEL -1", "CONTROLLERS 1"] + [l for l in lines if l.startswith("LP ")]
    rows += ["J %s %s" % tuple(l.split()[1:3]) for l in lines if l.startswith("JOY ")]
    path.write_text("\n".join(rows) + "\n")
    return str(path)


def dump(text):
    h = next((l.split()[1] for l in text.splitlines() if l.startswith("APUDUMP ")), None)
    return bytes.fromhex(h) if h else None


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--exe", required=True)
    p.add_argument("--scenario", default="attract")
    p.add_argument("--seed", type=int, default=1)
    p.add_argument("--frames", type=int, default=1200)
    p.add_argument("--every", type=int, default=1)
    p.add_argument("--dumps", type=int, default=6)
    o = p.parse_args()
    names = spcdis.Cfg().names
    scratch = spcdis.ROOT / "build/sound/check"
    scratch.mkdir(parents=True, exist_ok=True)
    log = pclockstep.original(o.scenario, o.seed, o.frames, {"APU_LOG": o.every})
    rep = replay(log, scratch / "diff.replay")
    env = {"FRAMES": str(o.frames)}
    out, err = pclockstep.program(o.exe, rep, dict(env, APU_LOG=str(o.every)))
    a, b = ({int(l.split()[1]): l.split()[2:5] for l in t.splitlines() if l.startswith("APU ")} for t in (log, out))
    both = sorted(set(a) & set(b))
    if not both: sys.exit("nothing to compare: %d samples from Mesen2, %d from the program\n%s" % (len(a), len(b), err[-500:]))
    bad = [[f for f in both if a[f][i] != b[f][i]] for i in range(3)]
    print(f"{o.scenario} seed {o.seed}: {len(both)} samples, video frames {both[0]}-{both[-1]}; different: memory without the echo buffer {len(bad[0])}, registers {len(bad[1])}, echo buffer {len(bad[2])} (first {bad[2][0] if bad[2] else '-'})")
    print("  memory:", " ".join(map(str, bad[0])) or "never", "\n  registers:", " ".join(map(str, bad[1])) or "never")
    for f in sorted(set(bad[0]) | set(bad[1]))[:o.dumps]:
        x = dump(pclockstep.original(o.scenario, o.seed, f + 5, {"APU_LOG": 100000, "APU_DUMP": f}))
        y = dump(pclockstep.program(o.exe, rep, dict(env, APU_DUMP=str(f)))[0])
        if not x or not y: print(f"  frame {f}: no dump from {'Mesen2' if not x else 'the program'}"); continue
        delay, echo = x[0x1007D] & 15, x[0x1006D] << 8
        rows = [k for k in range(0x10080) if x[k] != y[k] and not (0xF0 <= k <= 0xFF) and not (echo <= k < echo + max(delay * 2048, 4))]
        def name(k):
            if k >= 0x10000: return f"chip {k - 0x10000:02X}"
            base = max((n for n in names if n <= k and k - n < 16), default=None)
            return f"${k:04X}" + (f" {names[base]}+{k - base}" if base is not None else "")
        print(f"  frame {f}: {len(rows)} bytes: " + ", ".join(f"{name(k)} Mesen2 {x[k]:02X}, program {y[k]:02X}" for k in rows[:16]))
    return 1 if any(bad) else 0


if __name__ == "__main__":
    sys.exit(main())
