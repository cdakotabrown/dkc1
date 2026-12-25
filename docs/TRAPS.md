# Traps that cost time
## A picture sheet that no program opens
Cause: hi-res frames are 512 x 448, the others 256 x 224; the sheet took the first size for all. Do: `contact_sheet` in tools/shots.py thins them out. Seen in: attract, frame 600, 2026-12-24. The copy in ../dkc2 still has it.
## "Nothing seen" from a script that could not see anything
Cause: the first control of ram_exec.lua watched $808000, but the console starts in bank $00. Do: use an address that surely runs ($8080A9), and look that the control reports. 2026-12-24.
## Uploaded data lie 4 bytes further than the pointer says
Cause: each sound block has a header of 4 bytes (size, address), which $8AB504 skips even when it is given both. 2026-12-24.
## The probe misses the first frames
Cause: the start and the first screen run in bank $00, the mirror of $80; pads are read with other data banks, too. Do: watch every mirror (lockstep.lua, steps.lua). 2026-12-24.
## Every routine is PASS, and yet whole plays with the C differ
Two causes, both in the kernel, 2026-12-24. 1. Callers go on with a register that the NATIVE line does not name (Y after the pads): tools/results.py finds it. 2. No fault: a screen with its stack at $02FE leaves bytes below the stack
pointer that differ; tools/playcheck.py clears them in both plays (tidy_dead_stack in pc/src/main.c says what is thereby not compared). Do: run results.py and playcheck.py before saying that an area is right; look at the bytes before
blaming the check.
## make disasm forgets what the last runs saw
Cause: it makes build/game.cdl anew from cfg/code_map.txt. Do: tools/code_map.py pack first, always.
## tools/find_entries.py --verify says nothing, and yet an entry is wrong
An entry in cfg/entries.d moved by one byte (planted by the lead, 2026-12-24) decodes cleanly from there on: --verify cannot see it, --check does. A table too long, too short or with wrong widths is the other way round. Run both.
## A lockstep run of a level is identical, but hardly shows the level
Logos, title, choice of file and map take about 1,860 logic frames in `level:n`; with --frames 2400 about 130 frames of the level are left (lead, 2026-12-24). Do: use `room:n`, which waits for the level first, and read "n frames in level".
A small number can also be right: a bonus room (30, for example) ends by itself and $3E goes back to the level it belongs to, without a loading frame. In the PC program the level begins at about logic frame 1,650: play checks need --frames 4000.
## Random input that is not random
Symptom: more seeds and more levels show hardly any new code; the Kong stands still. Cause: `rnd() % 4` takes the lowest bits of a linear congruential generator, which only count 0-3; with 12 calls for each choice (RIGHT=1) one pad was
held for the whole run, seed 1: x+up. Found by `screens`, 2026-12-24; ../dkc3 had it repaired already, ../dkc2 not. Do: use the high bits (`>> 16`), and print the pads of a run once before trusting it. Everything measured with level:n, random, cover, ccheck
and playcheck before 14:15 on that day saw one pad for each seed (without RIGHT: four).
## A check of an area reports failures that its owner never saw
Cause (2026-12-24): the owner was testing with planted faults in c/ just then, and the lead's build took the tree's files (AREA=<area>). Do: accept an area only from published files (AREA=lead takes all others from build/good); plant faults in a
copy under build/. Without AREA make takes everybody's half-written files, so `make pc` alone fails while others work.
## An ASSUME that is only what was seen
c/loader_map.c took 7 maps for the limit, since the levels tried led only to the first ones; the table in the ROM has 13. Real calls of two other levels refuted it. Do: take each limit from the end of the table that sets the value.
## A routine called by C never comes back, and nobody notices
Symptom: none for a long time. original($BE9936) (called by step_animation when a Kong dies) sets up a new stack and goes on with a new screen; all the rest of the game then ran inside that call, one deeper with each death, and all comparisons stayed
identical. It would have ended with "original() does not return" after 20,000,000 steps: at 84-110 steps a frame that is 50-65 minutes without another death. Found by `player` from the code, measured by the lead, 2026-12-24. Now original() goes on at the top
(game_go_on) when S rises above its value at the call, or falls from $02xx to $01xx. The crash itself was calculated, not seen.
## The C reads a register less often than the original
Symptom: ccheck PASS, all plays with random pads identical, but a recording played with the C in place gets out of step and crashes much later (candy_1: `brk executed at $80041A` after logic frame 1491 of 2607).
Cause: read_pads_screens ($80C180) asks JOY1L three times, the C asked twice. On the console the value is the same; a recording hands out one entry for each read. Found by `ground`, 2026-12-24.
What to do: keep the number of reads of a register. ccheck compares results, not the number of reads, and playcheck plays no recordings: play the recordings of the menus with NATIVE=0 and NATIVE=1, too, before an area that touches the screens is accepted.
## "0 routines with a result not named", and one was
Symptom: tools/results.py reported 0, all plays with random pads were identical, but two recordings of Cranky's house crashed with NATIVE_POISON (`brk executed at $80206D`, logic frame 1420).
Cause: random_8 ($BFFA96) keeps Y, its caller pushes Y after the call, pulls it and uses it. results.py took a push for "only saved" and hid it behind --pushed. Since 2026-12-24 it follows a pushed register to its pull.
Two more that cost time on the way: NATIVE_POISON=0 spoils, too (only the presence of the variable counts); the names in a NATIVE line work through c/native_table.c, which is generated: a copy built by hand needs that file changed as well.
Recordings without HASH_EVERY print a hash of page 1, too: C and original always differ there, so comparing those lines shows nothing.
## Limits off by one were not found
Symptom: of twelve faults planted by the lead, five were not found by ccheck.py; most of those were a limit moved by one ($0160, 4, 6).
Causes, all in pc/src/native.c, mended on 2026-12-24: invented values aimed at a limit only when the compared number stood in memory as it is, not when it was calculated; a value that is only tested for zero was never changed in forced calls; a state
that led to new code was used once and forgotten; code reached only in runs that broke an ASSUME counted as run, and was never aimed at again.
What to do: look at "limits met exactly" and at the names of the others. A planted fault that is not found is a finding about the check: follow it up before saying that it was probably harmless.
## A script of one's own is imported instead of a module
Symptom: scripts that have nothing to do with it start a check again and again.
Cause: a file in a scratch folder with the name of a Python module (queue.py): `import queue` in any script next to it runs it.
What to do: names like chk_queue.py; code only behind `if __name__ == "__main__":`.
## An old program against a new list of waits
Symptom: pclockstep.py shows a difference in every scenario. Cause: the program was built before logic_done.json was changed. The tool refuses this now; build again.
## $1C at the hook of a level
In a level the pointer at $1C holds $A98E when the hook $80A976 is reached, not $80A9. Scenarios that wait for a frame routine have to know that.
## Down in the choice of players
goes from line 0 to line 2. 1 is the team, 2 the contest. With one pad the line does not move at all ($14F9, PadMissing): a recording that chooses needs PADS 2.
## A play compared every fifth frame
Symptom: tools/replaycheck.py said identical; the C left other values in X, Y and the flags at a set-up's `wai` than the original. Cause: the NMI pushes them; on screens with the stack at $02FE
they land in the buffer of sprites and are sent to OAM in the next screen's first frame, for one frame, and none of the six frames was a multiple of 5. Do: a fingerprint in every logic
frame for such a check (build/scratch/frames/replay1.py, reccheck.py --every 1). Nothing compares the registers at a `wai` call by call.
## A register set early in C is gone at the end
Symptom: the C sets the carry as the original leaves it, and with NATIVE_POISON=1 the play still differs. Cause: a later original() into another area's C; the poison spoils what
that routine's NATIVE line does not name. Do: set the registers a routine leaves as its last lines.
## A check that is not the same twice
Symptom: a difference in ccheck.py is gone when the run is repeated, also with the same seed. Cause: since 17:10 on 2026-12-24 the budget for invented calls was computing time; a busy computer made fewer of them, and all random numbers behind it
changed. Since 18:30 it is counted in instructions: the same seed, level and program give the same calls. What to do: a budget in a check is never a time.

## Checks that break when others use the computer
Symptom, 2026-12-24: with a load of 80 on 24 cores two checks ended with "time limit", though nothing had changed. Cause: limits by the clock on the wall, in three tools, and in native.c (`alarm(2)`: our C had two seconds, so a right routine could have been reported as wrong). Do: limits count computing time
(`game.run_limited`, `setitimer(ITIMER_VIRTUAL)`); compare old and new side by side before blaming a change.

## The sound CPU remembers a call that was wound back
Symptom: `ccheck.py state_exit_dark --replays goal22` hung for ever after the check of a call that leaves the level. Cause: a call that does not come back is wound back and made again by the game, but the sound CPU had heard the first try and waited for the rest of it. Do: native.c keeps the sound CPU's state at the
first touch of its ports and puts it back when the call is lost.

## "3687 of 3909 instructions compared" is not all of an area
The number counts what a routine reaches without its jump tables; the range had 5276. Everything behind a table is compared as part of its routine, but nobody saw which entries never ran. Do: `--cover`, and count over the range (tools/left.py).

## A recording crashes only inside the check
Symptom: "brk executed" in the recordings candy, funky and contestsave when kernel was checked with them; without the check they were identical. Cause: the check runs the reading of the pads twice, the recording handed out a new line of buttons each time, and from there on
every button came at the wrong frame. Do: native.c hands out a line only for the call that counts, and compares how many reads the original and the C make.

## A check hangs in the sound CPU
Symptom: `ccheck.py "player*" --replays practice` stood still behind frame 1057 until its time was up. Cause: invented values sent a DMA to the ports $2140-$2143. Writes by the CPU were held back during a rehearsal, those by DMA were not (`bbus_write`), so the sound CPU heard
bytes nobody sent and waited for the rest. Do: bus.c holds back both. To see where a program stands without a debugger: build/scratch/lead/where.c (SIGUSR1 prints the calls).

## "All limits met", and a limit off by one was not found
Symptom: two planted faults (`+ 0x18` to `+ 0x19`) passed, and the report named no limit that was missed. Cause: the check looked at cmp, cpx and cpy only. The game also compares with `sbc` or `adc` and a branch on the sign or the carry: 230 places against 841. Do: native.c
counts these too (limit: the result is 0). A limit may still be met and a fault pass, when a second condition has to hold in the same call: such places are compared by hand.
