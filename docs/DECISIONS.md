# Decisions
## 1. C and a PC port, no stage editor; own work under MIT; Enhanced only by the user's choice   2026-12-23, by the user
The wording is in CLAUDE.md, "Decided by the user".
## 2. First-day tools come from ../dkc2, not from the public repository                     2026-12-24, by the lead
Because: they are the same scripts, already adapted to HiROM with 4 MiB, on the same computer. The jump into a level (LEVEL in random_input.lua) was taken out: its addresses are DKC2's.
## 3. The entire game in C, and a PC port like Umihara Kawase's                              2026-12-24, by the user
Said after the verdict of phase 1. No system comes before the others. What 1. says stays: no stage editor, Enhanced features only after the user has picked them.
## 4. A group of agents works on it                                                          2026-12-24, by the user
"swarm it", without a number. Up to eight at the same time (the number in README.md), fewer while the DKC2 session needs the computer: 9 GB of memory and six places for the emulator are shared.
## 5. A translated program in which readable C replaces routine after routine                  2026-12-24, by the lead
Question: recompiler or hand-written C (kit/3-pc-program.md)? Decided: both, the way of ../dkc2, with its recompiler and runtime. Because: the user wants all of the game in C *and* a PC port; the runtime matched this game in the first
runs (attract, random play, four levels). Would change it: nothing seen so far.
## 6. A Fable agent for the hardest problem                                                  2026-12-24, by the user
The lead chose the problem: every indirect way to code (docs/dispatch.md), because names, C and coverage all depend on it. The other agents run on the usual model.
## 7. The program goes on emulating the sound CPU; its program in C stands beside it          2026-12-24, by the lead
Question: the sound CPU's driver is now in readable C (c/spc_*.c) and does the same as the original (tools/spccheck.py). Should the PC program use it? Decided: no, not in parity mode. Because: the C knows ticks, not cycles; its answers to the main
processor would come earlier than the original's, and the lockstep with Mesen2 would be lost. Would change it: a feature the user picks that needs it.
## 8. Fable agents for what nobody has yet                                                   2026-12-24, by the user
"let them finish, spin up any needed Fable agents to work on all we have left". The lead: three at once, so that there are eight with the five that run: frames (the screens' code that was left as the original's), play (levels from start to goal), frontend (window, saved states). When places
become free: assets (formats), release (packages, make test). Not started, because they are the user's: the choice of Enhanced features, publishing.
