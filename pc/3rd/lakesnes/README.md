# LakeSnes APU (vendored)

The SPC700 CPU, S-DSP and APU glue from [LakeSnes](https://github.com/angelo-wf/LakeSnes) by angelo_wf and
contributors, MIT license (`LICENSE.txt`), commit `9db90b86e46a377609305e298dd92d71cd1d4c8a`.

Local changes: `#include "snes.h"` became `lake_host.h`, and the `Snes` type `LakeHost` (the APU only reads
its `palTiming` flag), so these files don't clash with the port's own `pc/src/snes.h`. The timers' first
tick comes after SPC cycle 128 (timer 2: 16) instead of cycle 1, the phase Mesen2 has (lines marked `libble:`),
and `apu_cycle` calls `apu_cycle_hook` before every SPC cycle, which `pc/src/apu_glue.c` uses to stop the SPC
at an exact cycle, mid-instruction if need be (the SPC runs as a coroutine).
The S-DSP (`dsp.c`, `dsp.h`, one line of `apu.c`) works in 32 steps a sample, one in every cycle of the SPC700, as the hardware
does: what is read, latched and written in which step (KON and KOFF in every second sample, the echo buffer read in steps 22 and 23
and written in 29 and 30, ENVX, OUTX and ENDX voice by voice). LakeSnes computed a whole sample in the first of the 32 cycles. The
rate counter has 30720 states (LakeSnes: 30721). The arithmetic of voices, envelopes, BRR and the echo filter is LakeSnes's. The
state (`dsp_handleState`) has other fields than upstream's. With both changes the echo buffer and all registers are byte for byte
what Mesen2 has (`tools/pclockstep.py --apu 1`).
The PC port drives it from `pc/src/apu_glue.c`.
